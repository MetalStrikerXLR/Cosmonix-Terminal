#ifndef SSH_SESSION_H
#define SSH_SESSION_H

#include <QThread>
#include <QVariantMap>

#include <protocol-interface/ISession.h>

class SSHSession : public ISession
{
    Q_OBJECT

public:
    explicit SSHSession(const QVariantMap &config, QObject *parent = nullptr);
    ~SSHSession();

    QString sessionId() const override { return m_uuid; }
    QString sessionName() const override { return m_name; }
    State state() const override { return m_state; }

    void connectSession() override;
    void disconnectSession() override;
    void writeData(const QByteArray &data) override;

private:
    QString m_uuid;
    QString m_name;
    State m_state;
    QVariantMap m_config;
};

#endif // SSH_SESSION_H
