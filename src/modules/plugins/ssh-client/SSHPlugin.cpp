#include "SSHPlugin.h"
#include "SSHSession.h"

SSHPlugin::SSHPlugin(QObject *parent)
    : IProtocolPlugin(parent)
{
}

QString SSHPlugin::protocolId() const
{
    return QStringLiteral("ssh");
}

QString SSHPlugin::protocolName() const
{
    return QStringLiteral("SSH (Secure Shell)");
}

QString SSHPlugin::iconSource() const
{
    return QStringLiteral("qrc:/assets/icons/ssh.svg");
}

ISession* SSHPlugin::createSession(const QVariantMap &config, QObject *parent)
{
    return new SSHSession(config, parent);
}
