#include "init.h"
#include <QScreen>
#include <QPermissions>

init::init(QGuiApplication *app, QQmlApplicationEngine *engine, QObject *parent)
    : QObject(parent)
    , m_app(app)
    , m_engine(engine)
{
    m_appPath = QCoreApplication::applicationDirPath();
    m_engine->rootContext()->setContextProperty("appPath", m_appPath);
}

init::~init()
{

}

