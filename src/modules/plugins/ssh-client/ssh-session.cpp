#include "ssh-session.h"

#include <QUuid>
#include <QDebug>
#include <QThread>
#include <QThread>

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

SSHSession::~SSHSession()
{
    disconnectSession();
}

QString SSHSession::sessionId() const
{
    return m_uuid;
}

QString SSHSession::sessionName() const
{
    return m_name;
}

SessionInterface::State SSHSession::state() const
{
    return m_state;
}

TerminalBuffer* SSHSession::buffer() const
{
    return m_buffer;
}

SftpClient *SSHSession::sftpClient() const
{
    return m_sftpClient;
}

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

void SSHSession::writeData(const QByteArray &data)
{
    if (m_state != State::Connected || !m_channel) {
        return;
    }

    QMutexLocker locker(&m_sshMutex);
    ssh_channel_write(m_channel, data.data(), data.size());
}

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
