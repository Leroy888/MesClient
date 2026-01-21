#ifndef TCPMANAGER_H
#define TCPMANAGER_H

#include <QObject>
#include <QTcpSocket>

class TcpManager : public QObject
{
    Q_OBJECT
public:
    explicit TcpManager(QObject *parent = nullptr);
    virtual ~TcpManager();

    void ConnectToHost(const QString& strIp, int nPort);
    void DisconnectFromHost();
    void SendCommand(const QString& strCmd);

private:
    void initTcpSocket();
    virtual void parseData(const QString& strData);

protected slots:
    void onConnected();
    void onDisconnected();
    void onReadyRead();

signals:
    void sigConnected();
    void sigDisconnected();
    void sigReadData(QString);

private:
    QTcpSocket m_tcpSocket;
};

#endif // TCPMANAGER_H
