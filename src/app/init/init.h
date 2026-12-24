#ifndef INIT_H
#define INIT_H

#include <QGuiApplication>
#include <QObject>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include <plugin-manager/plugin-manager.h>

class init : public QObject
{
    Q_OBJECT

public:
    explicit init(QGuiApplication *, QQmlApplicationEngine *, QObject *parent = nullptr);
    ~init();

    void initPluginmanager();

private:

    QString m_appPath;

    QGuiApplication *m_app;
    QQmlApplicationEngine *m_engine;
};

#endif // INIT_H
