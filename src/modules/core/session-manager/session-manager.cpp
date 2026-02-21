#define SESSION_MANAGER_CPP
#include "session-manager.h"
#include <plugin-manager/plugin-manager.h>

#include <QDebug>

SessionManager::SessionManager(QObject *parent)
    : QObject(parent)
    , m_activeSession(nullptr)
{
}

SessionManager::~SessionManager()
{
    qDeleteAll(m_sessionList);
    m_sessionList.clear();
}

///////////////////////////////////
/// === SESSION MANAGEMENT ===  ///
///////////////////////////////////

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

void SessionManager::setSessionActiveById(const QString &sessionId)
{
    for (SessionInterface* session : m_sessionList) {
        if (session->sessionId() == sessionId) {
            setActiveSession(session);
            return;
        }
    }
}

QVariantList SessionManager::sessions() const
{
    QVariantList list;
    for (auto* session : m_sessionList) {
        list.append(QVariant::fromValue(session));
    }
    return list;
}

SessionInterface* SessionManager::activeSession() const
{
    return m_activeSession.data();
}

void SessionManager::setActiveSession(SessionInterface* session)
{
    if (m_activeSession != session) {
        m_activeSession = session;
        emit activeSessionChanged();
    }
}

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
