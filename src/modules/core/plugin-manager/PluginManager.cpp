#include "PluginManager.h"
#include <QCoreApplication>
#include <QDir>
#include <QPluginLoader>
#include <QDebug>

PluginManager::PluginManager(QObject *parent)
    : QObject(parent)
{
}

PluginManager::~PluginManager()
{
}

PluginManager* PluginManager::instance()
{
    static PluginManager *inst = new PluginManager(qApp);
    return inst;
}

/////////////////////////////////
/// === PLUGIN MANAGEMENT ===  ///
/////////////////////////////////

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
            auto *protocolPlugin = qobject_cast<IProtocolPlugin*>(plugin);
            if (protocolPlugin) {
                m_plugins.insert(protocolPlugin->protocolId(), protocolPlugin);
            }
        }
    }
    */
}

void PluginManager::registerPlugin(IProtocolPlugin *plugin)
{
    if (plugin && !m_plugins.contains(plugin->protocolId())) {
        m_plugins.insert(plugin->protocolId(), plugin);
        qDebug() << "Registered plugin:" << plugin->protocolId();
    }
}

QList<IProtocolPlugin*> PluginManager::plugins() const
{
    return m_plugins.values();
}

IProtocolPlugin* PluginManager::findPlugin(const QString &protocolId) const
{
    return m_plugins.value(protocolId, nullptr);
}
