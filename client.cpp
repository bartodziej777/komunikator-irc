#include "client.h"

Client::Client(QObject *parent) : QObject(parent), m_handshakeCompleted(false)
{
    socket = new QTcpSocket(this);

    connect(socket, &QTcpSocket::readyRead, this, &Client::onReadyRead);
    connect(socket, &QTcpSocket::connected, this, &Client::connected);

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    connect(socket, &QTcpSocket::errorOccurred, this, &Client::onError);
#else
    connect(socket, static_cast<void(QAbstractSocket::*)(QAbstractSocket::SocketError)>(&QAbstractSocket::error),
            this, &Client::onError);
#endif
}

void Client::connectToServer(const QString &ip, quint16 port, const QString &nick)
{
    m_nick = nick;
    m_handshakeCompleted = false;
    socket->abort();
    socket->connectToHost(ip, port);
}

void Client::sendMessage(const QString &message)
{
    if(socket->state() == QAbstractSocket::ConnectedState) {
        QString msgToSend = message + "\n";
        socket->write(msgToSend.toUtf8());
    }
}

QString Client::getNick() const
{
    return m_nick;
}

void Client::onReadyRead()
{
    QByteArray data = socket->readAll();
    QString msg = QString::fromUtf8(data);

    if (!m_handshakeCompleted) {
        if (msg.contains("Enter your nickname")) {
            socket->write((m_nick + "\n").toUtf8());
            socket->flush();
            m_handshakeCompleted = true;

            return;
        }
    }

    emit messageReceived(msg);
}

void Client::onError(QAbstractSocket::SocketError socketError)
{
    Q_UNUSED(socketError);
    emit connectionError(socket->errorString());
}
