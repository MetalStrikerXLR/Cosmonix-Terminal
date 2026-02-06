#ifndef IPROTOCOL_PLUGIN_H
#define IPROTOCOL_PLUGIN_H

#include <QObject>
#include <QString>
#include <QVariantMap>

#include <protocol-interface/ISession.h>

class IProtocolPlugin : public QObject
{
    Q_OBJECT

public:
    explicit IProtocolPlugin(QObject *parent = nullptr) : QObject(parent) {}
    virtual ~IProtocolPlugin() = default;

    /////////////////////////////////
    /// === PLUGIN METADATA ===  ///
    /////////////////////////////////

    virtual QString protocolId() const = 0;   // e.g. "ssh", "serial"
    virtual QString protocolName() const = 0; // e.g. "SSH (Secure Shell)"
    virtual QString iconSource() const = 0;   // path to icon

    /////////////////////////////////
    /// === SESSION CREATION === ///
    /////////////////////////////////

    virtual ISession* createSession(const QVariantMap &config, QObject *parent = nullptr) = 0;
};

#define IProtocolPlugin_iid "com.cosmonix.IProtocolPlugin"
Q_DECLARE_INTERFACE(IProtocolPlugin, IProtocolPlugin_iid)

#endif // IPROTOCOL_PLUGIN_H
