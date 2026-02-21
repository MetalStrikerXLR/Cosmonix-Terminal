#ifndef PLUGIN_INTERFACE_H
#define PLUGIN_INTERFACE_H

#include <QObject>
#include <QString>
#include <QVariantMap>

#include <protocol-interface/session-interface.h>

class PluginInterface : public QObject
{
    Q_OBJECT

public:
    explicit PluginInterface(QObject *parent = nullptr) : QObject(parent) {}
    virtual ~PluginInterface() = default;

    /////////////////////////////////
    /// === PLUGIN METADATA ===  ///
    /////////////////////////////////

    virtual QString protocolId() const = 0;   // e.g. "ssh", "serial"
    virtual QString protocolName() const = 0; // e.g. "SSH (Secure Shell)"
    virtual QString iconSource() const = 0;   // path to icon

    /////////////////////////////////
    /// === CORE INTERFACE === ///
    /////////////////////////////////

    virtual SessionInterface* createSession(const QVariantMap &config, QObject *parent = nullptr) = 0;
};

#define PluginInterface_iid "com.cosmonix.PluginInterface"
Q_DECLARE_INTERFACE(PluginInterface, PluginInterface_iid)

#endif // PLUGIN_INTERFACE_H
