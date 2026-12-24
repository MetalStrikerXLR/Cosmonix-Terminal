#include "ssh-session.h"

#include <QUuid>
#include <QDebug>
#include <QThread>
#include <QThread>

/**
 * @brief Constructs a managed SSH Session instance.
 * @param config Map containing connection credentials (`host`, `port`, `user`, `password`).
 * @param parent Optional parent QObject.
 */
SSHSession::SSHSession(const QVariantMap &config, QObject *parent)
    : SessionInterface(parent)
    , m_config(config)
    , m_state(State::Disconnected)
    , m_ssh(nullptr)
    , m_channel(nullptr)
    , m_stopFlag(false)
{
    m_uuid = QUuid::createUuid().toString(QUuid::WithoutBraces);
    m_name = config.value("name", QVariant("SSH Session")).toString();
    
    m_buffer = new TerminalBuffer(80, 24, this);
    m_parser = new AnsiParser(m_buffer, this);
    m_sftpClient = new SftpClient(&m_sshMutex, this);
}

/**
 * @brief Destroys the SSH session, ensuring immediate disconnection.
 */
SSHSession::~SSHSession()
{
    disconnectSession();
}

/**
 * @brief Retrieves the internal UUID assigned during instantiation.
 * @return String representing the UUID.
 */
QString SSHSession::sessionId() const
{
    return m_uuid;
}

/**
 * @brief Retrieves the user-assigned or default tab-display name.
 * @return Session display name.
 */
QString SSHSession::sessionName() const
{
    return m_name;
}

/**
 * @brief Retrieves the current connection lifecycle state.
 * @return State ENUM (Connecting, Connected, Disconnected, Error).
 */
SessionInterface::State SSHSession::state() const
{
    return m_state;
}

/**
 * @brief Retrieves the physical memory buffer backing this session.
 * @return Pointer to the TerminalBuffer instance.
 */
TerminalBuffer* SSHSession::buffer() const
{
    return m_buffer;
}

/**
 * @brief Retrieves the active SFTP client bound to this session's transport layer.
 * @return Pointer to the SftpClient instance.
 */
SftpClient *SSHSession::sftpClient() const
{
    return m_sftpClient;
}

/**
 * @brief Initiates an asynchronous connection attempt to the SSH host.
 * 
 * Safely guards against redundant connections, mutates internal state,
 * and passes execution to a background QtConcurrent thread.
 */
void SSHSession::connectSession()
{
    if (m_state != State::Disconnected) {
        return;
    }

    m_state = State::Connecting;
    emit stateChanged(m_state);

    m_stopFlag = false;
    m_connectFuture = QtConcurrent::run(&SSHSession::runConnect, this);
}

/**
 * @brief Safely terminates all session components and breaks connection.
 * 
 * Sets thread stop flags, forcibly unbinds the SFTP client, closes channels, 
 * disconnects network sockets, and destroys the libssh structures.
 */
void SSHSession::disconnectSession()
{
    m_stopFlag = true;
    
    // Explicitly clean up SFTP session before closing SSH session
    if (m_sftpClient) {
        m_sftpClient->setSshSession(nullptr);
    }
    
    if (m_channel) {
        QMutexLocker locker(&m_sshMutex);
        ssh_channel_close(m_channel);
        ssh_channel_free(m_channel);
        m_channel = nullptr;
    }

    if (m_ssh) {
        QMutexLocker locker(&m_sshMutex);
        ssh_disconnect(m_ssh);
        ssh_free(m_ssh);
        m_ssh = nullptr;
    }

    m_state = State::Disconnected;
    emit stateChanged(m_state);
}

/**
 * @brief Injects standard input data into the active SSH shell channel.
 * @param data Array of bytes (usually user keystrokes) to send.
 */
void SSHSession::writeData(const QByteArray &data)
{
    if (m_state != State::Connected || !m_channel) {
        return;
    }

    QMutexLocker locker(&m_sshMutex);
    ssh_channel_write(m_channel, data.data(), data.size());
}

/**
 * @brief Internal threaded runner executing the sequential libssh connection flow.
 * 
 * Phases: Create object -> Configure Socket -> Network Connect -> 
 * Host Key Validation -> Password Auth -> Channel Opening -> 
 * PTY Request -> Shell Request -> Bind SFTP Client -> Launch Read Loop.
 */
void SSHSession::runConnect()
{
    m_ssh = ssh_new();
    if (!m_ssh) {
        emit errorOccurred("Failed to create SSH session object");
        m_state = State::Error;
        emit stateChanged(m_state);
        return;
    }

    QString host = m_config.value("host").toString();
    int port = m_config.value("port", 22).toInt();
    QString user = m_config.value("user", "root").toString();
    QString pass = m_config.value("password").toString();

    ssh_options_set(m_ssh, SSH_OPTIONS_HOST, host.toUtf8().constData());
    ssh_options_set(m_ssh, SSH_OPTIONS_PORT, &port);
    ssh_options_set(m_ssh, SSH_OPTIONS_USER, user.toUtf8().constData());

    int rc = ssh_connect(m_ssh);
    if (rc != SSH_OK) {
        emit errorOccurred("Connection failed: " + QString::fromUtf8(ssh_get_error(m_ssh)));
        m_state = State::Error;
        emit stateChanged(m_state);
        return;
    }

    handleHostKey();

    rc = ssh_userauth_password(m_ssh, nullptr, pass.toUtf8().constData());
    if (rc != SSH_AUTH_SUCCESS) {
        emit errorOccurred("Authentication failed");
        m_state = State::Error;
        emit stateChanged(m_state);
        return;
    }

    m_channel = ssh_channel_new(m_ssh);
    if (!m_channel) {
        emit errorOccurred("Failed to create SSH channel");
        m_state = State::Error;
        emit stateChanged(m_state);
        return;
    }

    rc = ssh_channel_open_session(m_channel);
    if (rc != SSH_OK) {
        emit errorOccurred("Failed to open SSH session");
        m_state = State::Error;
        emit stateChanged(m_state);
        return;
    }

    rc = ssh_channel_request_pty_size(m_channel, "xterm-256color", m_buffer->cols(), m_buffer->rows());
    if (rc != SSH_OK) {
        emit errorOccurred("Failed to request PTY");
    }

    ssh_channel_request_shell(m_channel);
    m_sftpClient->setSshSession(m_ssh);

    m_state = State::Connected;
    emit stateChanged(m_state);

    m_readFuture = QtConcurrent::run(&SSHSession::runReadLoop, this);
}

/**
 * @brief Internal threaded loop polling for incoming data from the shell channel.
 * 
 * Constantly asks libssh for non-blocking read chunks. On success, data is
 * funneled immediately to the AnsiParser. Yields thread on no-data to prevent
 * aggressive CPU utilization.
 */
void SSHSession::runReadLoop()
{
    char buffer[4096];
    while (!m_stopFlag.load()) {
        int nbytes = 0;

        {
            QMutexLocker locker(&m_sshMutex);

            if (!m_channel || ssh_channel_is_eof(m_channel)) {
                break;
            }

            nbytes = ssh_channel_read_nonblocking(m_channel, buffer, sizeof(buffer), 0);
        }

        if (nbytes > 0) {
            QByteArray data(buffer, nbytes);
            m_parser->processData(data);
        }
        else if (nbytes == 0) {
            // No data, sleep a bit to avoid CPU pegging
            QThread::msleep(10);
        }
        else if (nbytes == SSH_ERROR) {
            if (!m_stopFlag.load()) {
                emit errorOccurred("SSH read error");
            }

            break;
        }
    }
}

/**
 * @brief Internal helper addressing server fingerprint checks.
 * 
 * Emits errors on mismatches or malicious changes. Automatically saves
 * new unknown signatures as trusted on first use.
 */
void SSHSession::handleHostKey()
{
    int rc = ssh_session_is_known_server(m_ssh);
    switch (rc) {
    case SSH_KNOWN_HOSTS_OK:
        break;
    case SSH_KNOWN_HOSTS_CHANGED:
        emit errorOccurred("Host key has changed! Security risk.");
        break;
    case SSH_KNOWN_HOSTS_OTHER:
        emit errorOccurred("Host key type mismatch.");
        break;
    case SSH_KNOWN_HOSTS_NOT_FOUND:
    case SSH_KNOWN_HOSTS_UNKNOWN:
        ssh_session_update_known_hosts(m_ssh);
        // Log informative toast
        emit errorOccurred("Trusting host on first use...");
        break;
    case SSH_KNOWN_HOSTS_ERROR:
        emit errorOccurred("Error checking host key");
        break;
    }
}
