#include "plugin-manager.h"

#include <QCoreApplication>
#include <QDir>
#include <QPluginLoader>
#include <QDebug>

PluginManager::PluginManager(QObject *parent)
    : QObject(parent)
{
}

PluginManager::~PluginManager() = default;

PluginManager *PluginManager::instance()
{
    static PluginManager *inst = new PluginManager(qApp);
    return inst;
}

void PluginManager::loadPlugins()
{
    // For MVP, we might statically link plugins. 
    // In a full implementation, we'd scan a directory:
    /*
    QDir pluginsDir(QCoreApplication::applicationDirPath());
    #if defined(Q_OS_MAC)
    pluginsDir.cdUp();
    pluginsDir.cd("PlugIns");
    #endif

    const auto entryList = pluginsDir.entryList(QDir::Files);
    for (const QString &fileName : entryList) {
        QPluginLoader loader(pluginsDir.absoluteFilePath(fileName));
        QObject *plugin = loader.instance();
        if (plugin) {
            auto *protocolPlugin = qobject_cast<PluginInterface*>(plugin);
            if (protocolPlugin) {
                m_plugins.insert(protocolPlugin->protocolId(), protocolPlugin);
            }
        }
    }
    */
}

void PluginManager::registerPlugin(PluginInterface *plugin)
{
    if (plugin && !m_plugins.contains(plugin->protocolId())) {
        m_plugins.insert(plugin->protocolId(), plugin);
        qInfo() << "Registered plugin:" << plugin->protocolId();
    }
}

QList<PluginInterface*> PluginManager::plugins() const
{
    return m_plugins.values();
}

PluginInterface* PluginManager::findPlugin(const QString &protocolId) const
{
    return m_plugins.value(protocolId, nullptr);
}
