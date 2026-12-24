#define SESSION_MANAGER_CPP
#include "session-manager.h"
#include <plugin-manager/plugin-manager.h>

#include <QDebug>

/**
 * @brief Constructs a new SessionManager.
 * @param parent Optional parent QObject.
 */
SessionManager::SessionManager(QObject *parent)
    : QObject(parent)
    , m_activeSession(nullptr)
{
}

/**
 * @brief Destroys the SessionManager and cleans up all managed sessions.
 */
SessionManager::~SessionManager()
{
    qDeleteAll(m_sessionList);
    m_sessionList.clear();
}

///////////////////////////////////
/// === SESSION MANAGEMENT ===  ///
///////////////////////////////////

/**
 * @brief Creates a new session using the appropriate protocol plugin.
 * 
 * Locates the requested protocol plugin via PluginManager, requests session
 * instantiation, wires up error handling, and automatically assigns it as active.
 * 
 * @param protocolId Protocol type to instantiate (e.g., "ssh").
 * @param config Configuration map to pass to the session factory.
 */
void SessionManager::createSession(const QString &protocolId, const QVariantMap &config)
{
    qDebug() << "Creating session for protocol:" << protocolId << "with config:" << config;
    
    auto *plugin = PluginManager::instance()->findPlugin(protocolId);
    if (!plugin) {
        qWarning() << "No plugin found for protocol:" << protocolId;
        return;
    }

    SessionInterface *session = plugin->createSession(config);
    if (!session) {
        qWarning() << "Failed to create session for protocol:" << protocolId;
        return;
    }

    m_sessionList.append(session);

    connect(session, &SessionInterface::errorOccurred, this, &SessionManager::notifyError);
    session->connectSession();

    // IMPORTANT: Emit sessionsChanged FIRST so QML updates the list,
    // then set active session so QML can find it in the updated list
    emit sessionsChanged();
    emit sessionCreated(session);
    
    setActiveSession(session);
}

/**
 * @brief Safely closes and destroys a session based on its UUID.
 * @param sessionId The unique internal ID of the session to terminate.
 */
void SessionManager::closeSession(const QString &sessionId)
{
    for (int i = 0; i < m_sessionList.size(); ++i) {
        if (m_sessionList[i]->sessionId() == sessionId) {
            SessionInterface* session = m_sessionList.takeAt(i);
            if (m_activeSession == session) {
                setActiveSession(nullptr);
            }
            session->deleteLater();
            emit sessionsChanged();
            break;
        }
    }
}

/**
 * @brief Shifts application focus by promoting a session to active.
 * @param sessionId The unique ID of the session to switch to.
 */
void SessionManager::setSessionActiveById(const QString &sessionId)
{
    for (SessionInterface* session : m_sessionList) {
        if (session->sessionId() == sessionId) {
            setActiveSession(session);
            return;
        }
    }
}

/**
 * @brief Retrieves the full list of tracked sessions as QVariants.
 * @return A list encompassing all active SessionInterface object pointers.
 */
QVariantList SessionManager::sessions() const
{
    QVariantList list;
    for (auto* session : m_sessionList) {
        list.append(QVariant::fromValue(session));
    }
    return list;
}

/**
 * @brief Gets the session currently in focus.
 * @return Pointer to the focused SessionInterface.
 */
SessionInterface* SessionManager::activeSession() const
{
    return m_activeSession.data();
}

/**
 * @brief Internal helper to update the active session pointer and emit changes.
 * @param session Pointer to set as active.
 */
void SessionManager::setActiveSession(SessionInterface* session)
{
    if (m_activeSession != session) {
        m_activeSession = session;
        emit activeSessionChanged();
    }
}

/**
 * @brief Checks if there is any running session supporting SFTP (SSH).
 * @return True if at least one session provides an `sftpClient` property.
 */
bool SessionManager::hasActiveSSHSession() const
{
    for (SessionInterface* session : m_sessionList) {
        // Check if session has sftpClient property (indicates SSH session)
        if (session && session->property("sftpClient").isValid()) {
            return true;
        }
    }
    return false;
}
