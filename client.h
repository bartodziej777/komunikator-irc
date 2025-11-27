#ifndef CLIENT_H
#define CLIENT_H

#include <QObject>
#include <QTcpSocket>

class Client : public QObject
{
    Q_OBJECT
public:
    explicit Client(QObject *parent = nullptr);

    void connectToServer(const QString &ip, quint16 port, const QString &nick);
    void sendMessage(const QString &message);
    QString getNick() const;

signals:
    void messageReceived(const QString &message);
    void connectionError(const QString &error);
    void connected();

private slots:
    void onReadyRead();
    void onError(QAbstractSocket::SocketError socketError);

private:
    QTcpSocket *socket;
    QString m_nick;
    bool m_handshakeCompleted;
};

#endif // CLIENT_H
