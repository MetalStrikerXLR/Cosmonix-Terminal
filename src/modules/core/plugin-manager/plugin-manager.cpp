#include "plugin-manager.h"

#include <QCoreApplication>
#include <QDir>
#include <QPluginLoader>
#include <QDebug>

/**
 * @brief Constructs a new PluginManager.
 * @param parent Optional parent QObject.
 */
PluginManager::PluginManager(QObject *parent)
    : QObject(parent)
{
}

/**
 * @brief Destroys the PluginManager.
 */
PluginManager::~PluginManager() = default;

/**
 * @brief Singleton instance accessor for PluginManager.
 * @return Pointer to the global PluginManager instance.
 */
PluginManager *PluginManager::instance()
{
    static PluginManager *inst = new PluginManager(qApp);
    return inst;
}

/**
 * @brief Scans and loads protocol plugins.
 * 
 * Uses static registration for MVP but leaves a provision for scanning
 * application directories and loading dynamic QPlugins.
 */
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

/**
 * @brief Manually registers a given plugin instance.
 * @param plugin Pointer to the PluginInterface implementation to register.
 */
void PluginManager::registerPlugin(PluginInterface *plugin)
{
    if (plugin && !m_plugins.contains(plugin->protocolId())) {
        m_plugins.insert(plugin->protocolId(), plugin);
        qInfo() << "Registered plugin:" << plugin->protocolId();
    }
}

/**
 * @brief Returns all currently loaded plugins.
 * @return A list of registered PluginInterface pointers.
 */
QList<PluginInterface*> PluginManager::plugins() const
{
    return m_plugins.values();
}

/**
 * @brief Looks up a specific plugin by its protocol ID.
 * @param protocolId The ID to search for (e.g., "ssh").
 * @return Pointer to the matched PluginInterface, or nullptr if not found.
 */
PluginInterface* PluginManager::findPlugin(const QString &protocolId) const
{
    return m_plugins.value(protocolId, nullptr);
}
