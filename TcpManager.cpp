#include "TcpManager.h"
#include <QHostAddress>
#include <QDebug>

TcpManager::TcpManager(QObject *parent)
    : QObject{parent}
{
    initTcpSocket();
}

TcpManager::~TcpManager()
{

}

void TcpManager::ConnectToHost(const QString &strIp, int nPort)
{
    m_tcpSocket.connectToHost(strIp, nPort);

}

void TcpManager::DisconnectFromHost()
{
    m_tcpSocket.disconnectFromHost();
}

void TcpManager::SendCommand(const QString &strCmd)
{
    m_tcpSocket.write(strCmd.toLatin1());
}

void TcpManager::initTcpSocket()
{
    connect(&m_tcpSocket, &QTcpSocket::connected, this, &TcpManager::onConnected);
    connect(&m_tcpSocket, &QTcpSocket::disconnected, this, &TcpManager::onDisconnected);
    connect(&m_tcpSocket, &QTcpSocket::readyRead, this, &TcpManager::onReadyRead);
}

void TcpManager::onConnected()
{
    emit sigConnected();
}

void TcpManager::onDisconnected()
{
    emit sigDisconnected();
}

void TcpManager::onReadyRead()
{
    QString strData = m_tcpSocket.readAll();
    qDebug()<<"read data:"<<strData;
    parseData(strData);
}

void TcpManager::parseData(const QString &strData)
{
    emit sigReadData(strData);
}

