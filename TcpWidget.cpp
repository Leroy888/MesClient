#include "TcpWidget.h"
#include "ui_TcpWidget.h"
#include <QTcpSocket>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include "TcpServer.h"
#include "TcpManager.h"
#include "FuncUtil.h"

TcpWidget::TcpWidget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::TcpWidget), m_isListening(false)
{
    ui->setupUi(this);

    initTcpSertver();
    ui->btnStop->setVisible(false);
    ui->btnDisContServer->setVisible(false);
}

TcpWidget::~TcpWidget()
{
    delete ui;
}

void TcpWidget::SendDataToLaser(const QString &strSN, const QString &strData)
{
    sendCfgToLaser(strSN, strData);
}

void TcpWidget::initTcpSertver()
{
    m_pTcpManager = std::make_unique<TcpManager>();
    connect(m_pTcpManager.get(), &TcpManager::sigConnected, this, &TcpWidget::onConnected);
    connect(m_pTcpManager.get(), &TcpManager::sigDisconnected, this, &TcpWidget::onDisconncted);
    connect(m_pTcpManager.get(), &TcpManager::sigReadData, this, &TcpWidget::onClientReadData);

    tcp_server_ = new TcpServer(this);
    connect(tcp_server_, &TcpServer::ClientConnected, this, &TcpWidget::onClientConnected);//监听
    connect(tcp_server_, &TcpServer::ClientDisconnected, this, &TcpWidget::onClientDisconnected);//监听
}

void TcpWidget::onClientConnected(qintptr handle, QTcpSocket* socket)
{
    ui->textEditTcp->append(QStringLiteral("客户端已连接"));
    m_socketMap.insert(handle, socket);
    connect(socket, &QTcpSocket::readyRead,[=]() {
        onServerReadData(handle, socket);
    });
}

void TcpWidget::onClientDisconnected(qintptr handle)
{
    ui->textEditTcp->append(QStringLiteral("客户端断开连接"));
    if(!m_isListening)
        return;

    if(m_socketMap.contains(handle))
    {
        QAbstractSocket::SocketState state = m_socketMap.value(handle)->state();

        if( state != QAbstractSocket::UnconnectedState)
        {
            m_socketMap.value(handle)->disconnectFromHost();
        }

        m_socketMap.remove(handle);
    }
}

void TcpWidget::on_rdBtnServer_clicked()
{
    ui->stackedWidget->setCurrentIndex(0);
}

void TcpWidget::on_rdBtnClient_clicked()
{
    ui->stackedWidget->setCurrentIndex(1);
}

void TcpWidget::on_btnStart_clicked()
{
    if(!tcp_server_->listen(QHostAddress::Any, ui->lineEdit_SeverPort->text().toInt())) {
        qDebug()<<tcp_server_->errorString();    //错误信息
        ui->textEditTcp->append("Start listen failed");
        return;
    }
    m_isListening = true;
    qDebug()<<"listening";    //错误信息
    //ui->textEditTcp->setPlainText("Start listening");
    ui->textEditTcp->append("Start listening");
    ui->btnStart->setVisible(false);
    ui->btnStop->setVisible(true);
}

void TcpWidget::on_btnStop_clicked()
{
    closeServer();
    ui->btnStart->setVisible(true);
    ui->btnStop->setVisible(false);
}

void TcpWidget::closeServer()
{
    m_isListening = false;
    if(!m_socketMap.isEmpty())
    {
        for(const auto socket : std::as_const(m_socketMap))
        {
            //  socket->disconnectFromHost();
            qDebug()<<"socket disconnect from host";
            if(socket->state() != QAbstractSocket::UnconnectedState)
                socket->abort();
        }
    }
    tcp_server_->close();
    m_socketMap.clear();
}


void TcpWidget::on_btnSeverSend_clicked()
{
    if(m_socketMap.empty())
        return;
    qint64 bytesWritten = m_socketMap.begin().value()->write(ui->lineEdit_ServerData->text().toUtf8());
    if(-1 == bytesWritten)
    {
        ui->textEditTcp->append(QStringLiteral("给客户端发送数据失败，结果：") + QString::number(bytesWritten));
        return;
    }
    if (!m_socketMap.begin().value()->waitForBytesWritten(5000)) { // 5秒超时
        ui->textEditTcp->append(QStringLiteral("给客户端发送数据超时"));
        return;
    }
    ui->textEditTcp->append(QStringLiteral("给客户端发送数据完成，结果：") + QString::number(bytesWritten));
}


void TcpWidget::on_btnParseSend_clicked()
{
    QString strCfg;

    FuncUtil::ParseQueryData(ui->textEditTcp->toPlainText(), strCfg);
    sendCfgToLaser(ui->lineEditSN->text(), strCfg);
}

void TcpWidget::sendCfgToLaser(const QString &strSN, const QString &strCfg)
{
    ui->textEditTcp->append(QStringLiteral("发送镭雕数据"));
    if(m_socketMap.isEmpty())
        return;
    QString strData = QString("E3_ChangeText SN " + strSN) + "\r\n"
                      + QString("E3_ChangeText CFG " + strCfg) + "\r\n";

    m_socketMap.begin().value()->write(strData.toUtf8());
    ui->textEditTcp->append(strData);
}

void TcpWidget::on_btnConnect_clicked()
{
    m_pTcpManager->ConnectToHost(ui->lineEdit_clientIP->text(), ui->lineEdit_ClientPort->text().toInt());
}


void TcpWidget::on_btnDisContServer_clicked()
{
    m_pTcpManager->DisconnectFromHost();
}

void TcpWidget::on_btnClientSend_clicked()
{
    m_pTcpManager->SendCommand(ui->lineEditClientData->text());
}

void TcpWidget::onConnected()
{
    ui->textEditTcp->append(QStringLiteral("连接成功"));
    ui->btnConnect->setVisible(false);
    ui->btnDisContServer->setVisible(true);
}

void TcpWidget::onDisconncted()
{
    ui->textEditTcp->append(QStringLiteral("断开连接"));
    ui->btnConnect->setVisible(true);
    ui->btnDisContServer->setVisible(false);
}

void TcpWidget::onClientReadData(QString strData)
{
    ui->textEditTcp->append(QStringLiteral("收到服务端返回的数据：") + strData);
}

void TcpWidget::onServerReadData(qintptr handle, QTcpSocket *socket)
{
    QByteArray byteArray = socket->readAll();

    ui->textEditTcp->append(QStringLiteral("收到客户端返回的数据：") + byteArray);
}

