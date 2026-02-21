#ifndef SSH_PLUGIN_H
#define SSH_PLUGIN_H

#include <protocol-interface/plugin-interface.h>

class SSHPlugin : public PluginInterface
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID PluginInterface_iid)
    Q_INTERFACES(PluginInterface)

public:
    explicit SSHPlugin(QObject *parent = nullptr);
    ~SSHPlugin();

    QString protocolId() const override;
    QString protocolName() const override;
    QString iconSource() const override;

    SessionInterface* createSession(const QVariantMap &config, QObject *parent = nullptr) override;
};

#endif // SSH_PLUGIN_H
