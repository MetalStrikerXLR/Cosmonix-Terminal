#ifndef SESSION_INTERFACE_H
#define SESSION_INTERFACE_H

#include <QObject>
#include <QPointer>
#include <QQmlEngine>

#include <terminal-engine/terminal-buffer.h>

class SessionInterface : public QObject
{
    Q_OBJECT
    QML_UNCREATABLE("SessionInterface is an abstract interface")

    Q_PROPERTY(QString id READ sessionId CONSTANT)
    Q_PROPERTY(QString sessionId READ sessionId CONSTANT)
    Q_PROPERTY(QString name READ sessionName CONSTANT)
    Q_PROPERTY(State state READ state NOTIFY stateChanged)
    Q_PROPERTY(TerminalBuffer* buffer READ buffer CONSTANT)

public:
    explicit SessionInterface(QObject *parent = nullptr) : QObject(parent) {}
    virtual ~SessionInterface() = default;

    //////////////////////////////
    /// === SESSION STATES === ///
    //////////////////////////////

    enum State {
        Disconnected,
        Connecting,
        Connected,
        Error
    };
    Q_ENUM(State)

    ///////////////////////////////
    /// === CORE INTERFACE ===  ///
    ///////////////////////////////

    Q_INVOKABLE virtual void connectSession() = 0;
    Q_INVOKABLE virtual void disconnectSession() = 0;
    Q_INVOKABLE virtual void writeData(const QByteArray &data) = 0;

    virtual QString sessionId() const = 0;
    virtual QString sessionName() const = 0;
    virtual State state() const = 0;
    virtual TerminalBuffer* buffer() const { return nullptr; }

signals:
    void stateChanged(SessionInterface::State newState);
    void dataReceived(const QByteArray &data);
    void errorOccurred(const QString &message);
};

#endif // SESSION_INTERFACE_H
