#ifndef ISESSION_H
#define ISESSION_H

#include <QObject>
#include <QString>

class ISession : public QObject
{
    Q_OBJECT

public:
    explicit ISession(QObject *parent = nullptr) : QObject(parent) {}
    virtual ~ISession() = default;

    //////////////////////////////
    /// === SESSION STATES === ///
    //////////////////////////////

    enum State {
        Disconnected,
        Connecting,
        Connected,
        Error
    };

    ///////////////////////////////
    /// === CORE INTERFACE ===  ///
    ///////////////////////////////

    virtual QString sessionId() const = 0;
    virtual QString sessionName() const = 0;
    virtual State state() const = 0;

    Q_INVOKABLE virtual void connectSession() = 0;
    Q_INVOKABLE virtual void disconnectSession() = 0;

    Q_INVOKABLE virtual void writeData(const QByteArray &data) = 0;

signals:
    void stateChanged(ISession::State newState);
    void dataReceived(const QByteArray &data);
    void errorOccurred(const QString &message);
};

#endif // ISESSION_H
