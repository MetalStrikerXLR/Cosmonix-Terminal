#ifndef SESSION_MANAGER_H
#define SESSION_MANAGER_H

#include <QObject>
#include <QQmlEngine>
#include <QVariantList>
#include <QPointer>

#include <protocol-interface/ISession.h>

class SessionManager : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit SessionManager(QObject *parent = nullptr);
    ~SessionManager();

    ///////////////////////////////////
    /// === SESSION MANAGEMENT ===  ///
    ///////////////////////////////////

    Q_INVOKABLE void createSession(const QString &protocolId, const QVariantMap &config);
    Q_INVOKABLE void closeSession(const QString &sessionId);
    Q_INVOKABLE void setSessionActiveById(const QString &sessionId);
    
    Q_PROPERTY(QVariantList sessions READ sessions NOTIFY sessionsChanged FINAL)
    Q_PROPERTY(ISession* activeSession READ activeSession WRITE setActiveSession NOTIFY activeSessionChanged FINAL)
    Q_PROPERTY(bool hasActiveSSHSession READ hasActiveSSHSession NOTIFY sessionsChanged FINAL)

    QVariantList sessions() const;
    ISession* activeSession() const;
    void setActiveSession(ISession* session);
    bool hasActiveSSHSession() const;

signals:
    void sessionsChanged();
    void activeSessionChanged();
    void sessionCreated(ISession* session);
    void notifyError(const QString &message);
    void notifyInfo(const QString &message);

private:
    QList<ISession*> m_sessionList;
    QPointer<ISession> m_activeSession;
};

#endif // SESSION_MANAGER_H
