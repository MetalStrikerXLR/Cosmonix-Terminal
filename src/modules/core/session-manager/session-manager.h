#ifndef SESSION_MANAGER_H
#define SESSION_MANAGER_H

#include <QObject>
#include <QQmlEngine>
#include <QVariantList>
#include <QPointer>

#include <protocol-interface/session-interface.h>

class SessionManager : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QVariantList sessions READ sessions NOTIFY sessionsChanged FINAL)
    Q_PROPERTY(SessionInterface* activeSession READ activeSession WRITE setActiveSession NOTIFY activeSessionChanged FINAL)
    Q_PROPERTY(bool hasActiveSSHSession READ hasActiveSSHSession NOTIFY sessionsChanged FINAL)

public:
    explicit SessionManager(QObject *parent = nullptr);
    ~SessionManager();

    ///////////////////////////////////
    /// === SESSION MANAGEMENT ===  ///
    ///////////////////////////////////

    Q_INVOKABLE void createSession(const QString &protocolId, const QVariantMap &config);
    Q_INVOKABLE void closeSession(const QString &sessionId);
    Q_INVOKABLE void setSessionActiveById(const QString &sessionId);

    QVariantList sessions() const;
    SessionInterface* activeSession() const;
    void setActiveSession(SessionInterface* session);
    bool hasActiveSSHSession() const;

signals:
    void sessionsChanged();
    void activeSessionChanged();
    void sessionCreated(SessionInterface* session);
    void notifyError(const QString &message);
    void notifyInfo(const QString &message);

private:
    QList<SessionInterface*> m_sessionList;
    QPointer<SessionInterface> m_activeSession;
};

#endif // SESSION_MANAGER_H
