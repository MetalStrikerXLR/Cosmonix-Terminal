#ifndef PLUGIN_MANAGER_H
#define PLUGIN_MANAGER_H

#include <QObject>
#include <QList>
#include <QMap>
#include <protocol-interface/IProtocolPlugin.h>

class PluginManager : public QObject
{
    Q_OBJECT

public:
    explicit PluginManager(QObject *parent = nullptr);
    ~PluginManager();

    static PluginManager* instance();

    /////////////////////////////////
    /// === PLUGIN MANAGEMENT ===  ///
    /////////////////////////////////

    void loadPlugins();
    void registerPlugin(IProtocolPlugin *plugin);
    QList<IProtocolPlugin*> plugins() const;
    IProtocolPlugin* findPlugin(const QString &protocolId) const;

private:
    QMap<QString, IProtocolPlugin*> m_plugins;
};

#endif // PLUGIN_MANAGER_H
