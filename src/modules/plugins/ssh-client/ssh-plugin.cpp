#include "ssh-plugin.h"
#include "ssh-session.h"

/**
 * @brief Constructs the SSH Protocol Plugin.
 * @param parent Optional parent QObject.
 */
SSHPlugin::SSHPlugin(QObject *parent)
    : PluginInterface(parent)
{
}

/**
 * @brief Destroys the SSH Protocol Plugin.
 */
SSHPlugin::~SSHPlugin() = default;

/**
 * @brief Returns the unique internal identifier for this protocol.
 * @return String literal "ssh".
 */
QString SSHPlugin::protocolId() const
{
    return QStringLiteral("ssh");
}

/**
 * @brief Returns the human-readable display name for this protocol.
 * @return String literal "SSH (Secure Shell)".
 */
QString SSHPlugin::protocolName() const
{
    return QStringLiteral("SSH (Secure Shell)");
}

/**
 * @brief Returns the resource path to the UI icon for this protocol.
 * @return Path to the SSH icon SVG.
 */
QString SSHPlugin::iconSource() const
{
    return QStringLiteral("qrc:/assets/icons/ssh.svg");
}

/**
 * @brief Factory method instantiating a new SSH Session.
 * @param config Creation arguments including host, port, user, and password.
 * @param parent Optional generic parent.
 * @return A new SSHSession instance cast as a SessionInterface constraint.
 */
SessionInterface* SSHPlugin::createSession(const QVariantMap &config, QObject *parent)
{
    return new SSHSession(config, parent);
}
