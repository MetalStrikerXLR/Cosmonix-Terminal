#ifndef PLUGIN_MANAGER_H
#define PLUGIN_MANAGER_H

#include <QObject>
#include <QList>
#include <QMap>

#include <protocol-interface/plugin-interface.h>

class PluginManager : public QObject
{
    Q_OBJECT
    // QML_ELEMENT
    // QML_SINGLETON

public:
    explicit PluginManager(QObject *parent = nullptr);
    ~PluginManager();

    static PluginManager* instance();

    /////////////////////////////////
    /// === PLUGIN MANAGEMENT ===  //
    /////////////////////////////////

    void loadPlugins();
    void registerPlugin(PluginInterface *plugin);

    QList<PluginInterface*> plugins() const;
    PluginInterface* findPlugin(const QString &protocolId) const;

private:
    QMap<QString, PluginInterface*> m_plugins;
};

#endif // PLUGIN_MANAGER_H
