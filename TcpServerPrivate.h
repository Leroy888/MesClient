#ifndef TCPSERVERPRIVATE_H
#define TCPSERVERPRIVATE_H

#include <QObject>
#include <QTcpSocket>

class TcpSocket : public QTcpSocket {
    Q_OBJECT
public:
    /**
     * @brief 构造函数
     * @param socketDescriptor 连接句柄
     * @param parent 父QObject
     */
    TcpSocket(qintptr handle, QObject *parent = 0);
signals:
    /*
     * 已断开连接信号
     */
    void ClientDisconnected(qintptr);
public slots:
    /**
     * @brief 断开连接
     * @param handle 连接句柄
     */
    void DisconnectSocket(qintptr handle);
private:
    qintptr handle_;
};

class TcpServerPrivate
{
public:
    QMap<int, TcpSocket *> clients; ///所有连接的map
};

#endif // TCPSERVERPRIVATE_H
