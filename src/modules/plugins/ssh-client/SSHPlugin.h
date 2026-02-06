#ifndef SSH_PLUGIN_H
#define SSH_PLUGIN_H

#include <protocol-interface/IProtocolPlugin.h>

class SSHPlugin : public IProtocolPlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID IProtocolPlugin_iid)
    Q_INTERFACES(IProtocolPlugin)

public:
    explicit SSHPlugin(QObject *parent = nullptr);

    QString protocolId() const override;
    QString protocolName() const override;
    QString iconSource() const override;

    ISession* createSession(const QVariantMap &config, QObject *parent = nullptr) override;
};

#endif // SSH_PLUGIN_H
