#include "chatwindow.h"
#include "ui_chatwindow.h"

ChatWindow::ChatWindow(Client *client, QWidget *parent) :
    QWidget(parent),
    ui(new Ui::ChatWindow),
    m_client(client)
{
    ui->setupUi(this);

    this->setWindowTitle("Czat - " + m_client->getNick());

    connect(m_client, &Client::messageReceived, this, &ChatWindow::updateChat);

    connect(ui->messageInput, &QLineEdit::returnPressed, this, &ChatWindow::on_sendBtn_clicked);
}

ChatWindow::~ChatWindow()
{
    delete ui;
}

void ChatWindow::on_sendBtn_clicked()
{
    QString msg = ui->messageInput->text();
    if(!msg.isEmpty()) {
        m_client->sendMessage(msg);
        ui->chatDisplay->append("<b>Ja:</b> " + msg); 
        ui->messageInput->clear();
    }
}

void ChatWindow::updateChat(QString message)
{
    ui->chatDisplay->append(message.trimmed());
}
