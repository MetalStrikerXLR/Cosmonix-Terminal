#include "init.h"
#include <QScreen>
#include <QPermissions>

#include <ssh-client/ssh-plugin.h>

init::init(QGuiApplication *app, QQmlApplicationEngine *engine, QObject *parent)
    : QObject(parent)
    , m_app(app)
    , m_engine(engine)
{
    m_appPath = QCoreApplication::applicationDirPath();
    m_engine->rootContext()->setContextProperty("appPath", m_appPath);

    initPluginmanager();
}

init::~init()
{
}

void init::initPluginmanager()
{
    // Initialize core components
    PluginManager::instance()->loadPlugins();

    // Statically register plugins for MVP
    PluginManager::instance()->registerPlugin(new SSHPlugin(this));
}

