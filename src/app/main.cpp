#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QIcon>

#include <init.h>

#define Q(x) #x
#define QUOTE(x) Q(x)

/**
 * @brief Primary entry point for the Cosmonix Terminal application.
 * 
 * Initializes the Qt framework, sets application metadata variables
 * from CMake, and loads the QML application engine.
 * 
 * @param argc Count of command-line arguments.
 * @param argv Array of command-line argument strings.
 * @return Standard application exit code.
 */
int main(int argc, char *argv[])
{
    QCoreApplication::setOrganizationName(QUOTE(ORG_NAME));
    QCoreApplication::setOrganizationDomain(QUOTE(APP_BUNDLE_IDENTIFIER));
    QCoreApplication::setApplicationName(QUOTE(APP_NAME));
    QCoreApplication::setApplicationVersion(QUOTE(PROJECT_VERSION));

    QGuiApplication app(argc, argv);
    QQmlApplicationEngine engine;

    app.setWindowIcon(QIcon(":/Cosmonix/Assets/icons/logo.ico"));

    // Initialize backend modules
    std::unique_ptr<init> m_init(new init(&app, &engine, &engine));

    engine.addImportPath(":/");
    engine.addImportPath(":/Cosmonix");
    engine.addImportPath(":/Cosmonix/Assets");
    engine.addImportPath(":/Cosmonix/Components");

    const QUrl url(QStringLiteral("qrc:/Cosmonix/Components/main.qml"));
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated,
                     &app, [url](QObject *obj, const QUrl &objUrl) {
        if (!obj && url == objUrl)
            QCoreApplication::exit(-1);
    }, Qt::QueuedConnection);

    engine.load(url);

    return app.exec();
}
