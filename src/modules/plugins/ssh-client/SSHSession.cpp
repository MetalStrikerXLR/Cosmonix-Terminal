#include "SSHSession.h"
#include <QUuid>
#include <QDebug>

SSHSession::SSHSession(const QVariantMap &config, QObject *parent)
    : ISession(parent)
    , m_config(config)
    , m_state(State::Disconnected)
{
    m_uuid = QUuid::createUuid().toString(QUuid::WithoutBraces);
    m_name = config.value("name", QVariant("SSH Session")).toString();
}

SSHSession::~SSHSession()
{
    disconnectSession();
}

void SSHSession::connectSession()
{
    if (m_state != State::Disconnected) return;

    m_state = State::Connecting;
    emit stateChanged(m_state);

    // TODO: Implement libssh connection logic here
    qDebug() << "Connecting to SSH:" << m_config.value("host").toString();
    
    // Placeholder success
    m_state = State::Connected;
    emit stateChanged(m_state);
}

void SSHSession::disconnectSession()
{
    if (m_state == State::Disconnected) return;

    m_state = State::Disconnected;
    emit stateChanged(m_state);
}

void SSHSession::writeData(const QByteArray &data)
{
    if (m_state != State::Connected) return;

    // TODO: Send data through libssh channel
    qDebug() << "SSH Write:" << data;
}
