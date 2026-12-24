#include "init.h"
#include <QScreen>
#include <QPermissions>

#include <ssh-client/ssh-plugin.h>

/**
 * @brief Constructs the application initializer.
 * 
 * Sets up references to the main QGuiApplication and QQmlApplicationEngine,
 * and exposes the application directory path to the QML context.
 * 
 * @param app Pointer to the main QGuiApplication instance.
 * @param engine Pointer to the QQmlApplicationEngine instance.
 * @param parent Optional parent QObject.
 */
init::init(QGuiApplication *app, QQmlApplicationEngine *engine, QObject *parent)
    : QObject(parent)
    , m_app(app)
    , m_engine(engine)
{
    m_appPath = QCoreApplication::applicationDirPath();
    m_engine->rootContext()->setContextProperty("appPath", m_appPath);

    initPluginmanager();
}

/**
 * @brief Destroys the application initializer.
 */
init::~init()
{
}

/**
 * @brief Initializes and loads available protocol plugins.
 * 
 * This method directly bootstraps core systems like the PluginManager and 
 * statically registers backend modules (e.g. SSHPlugin) for the application.
 */
void init::initPluginmanager()
{
    // Initialize core components
    PluginManager::instance()->loadPlugins();

    // Statically register plugins for MVP
    PluginManager::instance()->registerPlugin(new SSHPlugin(this));
}

