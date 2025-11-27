#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include <QMessageBox>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , chatWindow(nullptr)
{
    ui->setupUi(this);
    client = new Client(this);

    connect(client, &Client::connected, this, &MainWindow::onConnected);
    connect(client, &Client::connectionError, this, &MainWindow::onConnectionError);

    ui->addr->setText("127.0.0.1");
    ui->port->setText("8888");
}

MainWindow::~MainWindow()
{
    delete ui;
    if(chatWindow) delete chatWindow;
}

void MainWindow::on_btn_clicked()
{
    QString nick = ui->nick->text();
    QString addr = ui->addr->text();
    bool portOk;
    quint16 port = ui->port->text().toUShort(&portOk);

    if(nick.isEmpty() || addr.isEmpty() || !portOk) {
        QMessageBox::warning(this, "Błąd", "Proszę uzupełnić poprawnie wszystkie pola.");
        return;
    }

    ui->btn->setEnabled(false);
    ui->btn->setText("Łączenie...");
    client->connectToServer(addr, port, nick);
}

void MainWindow::onConnected()
{
    ui->btn->setEnabled(true);
    ui->btn->setText("Connect");

    chatWindow = new ChatWindow(client);
    chatWindow->show();

    this->hide();

    connect(chatWindow, &QWidget::destroyed, this, &MainWindow::close);
}

void MainWindow::onConnectionError(QString error)
{
    ui->btn->setEnabled(true);
    ui->btn->setText("Connect");
    QMessageBox::critical(this, "Błąd połączenia", error);
}
