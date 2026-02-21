#include "ssh-plugin.h"
#include "ssh-session.h"

SSHPlugin::SSHPlugin(QObject *parent)
    : PluginInterface(parent)
{
}

SSHPlugin::~SSHPlugin() = default;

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

SessionInterface* SSHPlugin::createSession(const QVariantMap &config, QObject *parent)
{
    return new SSHSession(config, parent);
}
