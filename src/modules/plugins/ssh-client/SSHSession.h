#ifndef SSH_SESSION_H
#define SSH_SESSION_H

#include <QVariantMap>
#include <QFuture>
#include <QtConcurrent>
#include <atomic>

#include <protocol-interface/ISession.h>
#include <terminal-engine/AnsiParser.h>
#include <terminal-engine/TerminalBuffer.h>

#include <libssh/libssh.h>
#include <QMutex>

class SSHSession : public ISession
{
    Q_OBJECT

    Q_PROPERTY(TerminalBuffer* buffer READ buffer CONSTANT)

public:
    explicit SSHSession(const QVariantMap &config, QObject *parent = nullptr);
    ~SSHSession();

    QString sessionId() const override { return m_uuid; }
    QString sessionName() const override { return m_name; }
    State state() const override { return m_state; }

    void connectSession() override;
    void disconnectSession() override;
    void writeData(const QByteArray &data) override;

    // External objects
    TerminalBuffer* buffer() const;

private:
    void runConnect();
    void runReadLoop();
    void handleHostKey();

    QString m_uuid;
    QString m_name;
    State m_state;
    QVariantMap m_config;

    // libssh handles
    ssh_session m_ssh;
    ssh_channel m_channel;

    // Threading
    std::atomic<bool> m_stopFlag;
    QFuture<void> m_connectFuture;
    QFuture<void> m_readFuture;

    // Engine
    TerminalBuffer *m_buffer;
    AnsiParser *m_parser;
    QMutex m_sshMutex;
};

#endif // SSH_SESSION_H
