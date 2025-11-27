#ifndef CHATWINDOW_H
#define CHATWINDOW_H

#include <QWidget>
#include "client.h"

namespace Ui {
class ChatWindow;
}

class ChatWindow : public QWidget
{
    Q_OBJECT

public:
    explicit ChatWindow(Client *client, QWidget *parent = nullptr);
    ~ChatWindow();

private slots:
    void on_sendBtn_clicked();
    void updateChat(QString message);

private:
    Ui::ChatWindow *ui;
    Client *m_client;
};

#endif
