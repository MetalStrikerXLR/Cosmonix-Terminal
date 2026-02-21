#ifndef SSH_SESSION_H
#define SSH_SESSION_H

#include <QVariantMap>
#include <QFuture>
#include <QtConcurrent>
#include <atomic>

#include <protocol-interface/session-interface.h>
#include <terminal-engine/ansi-parser.h>
#include <terminal-engine/terminal-buffer.h>

#include <libssh/libssh.h>
#include <QMutex>
#include "sftp-client.h"

class SSHSession : public SessionInterface
{
    Q_OBJECT

    Q_PROPERTY(SftpClient* sftpClient READ sftpClient CONSTANT)

public:
    explicit SSHSession(const QVariantMap &config, QObject *parent = nullptr);
    ~SSHSession();

    QString sessionId() const override;
    QString sessionName() const override;
    State state() const override;

    void connectSession() override;
    void disconnectSession() override;
    void writeData(const QByteArray &data) override;

    // External objects
    TerminalBuffer* buffer() const override;
    SftpClient* sftpClient() const;

private:
    void runConnect();
    void runReadLoop();
    void handleHostKey();

private:
    // Engine
    TerminalBuffer *m_buffer;
    AnsiParser *m_parser;
    SftpClient *m_sftpClient;
    QMutex m_sshMutex;

    QString m_uuid;
    QString m_name;
    State m_state;
    QVariantMap m_config;

    ssh_session m_ssh;
    ssh_channel m_channel;

    std::atomic<bool> m_stopFlag;
    QFuture<void> m_connectFuture;
    QFuture<void> m_readFuture;
};

#endif // SSH_SESSION_H
