#ifndef TCPWIDGET_H
#define TCPWIDGET_H

#include <QWidget>
#include <QTcpSocket>

namespace Ui {
class TcpWidget;
}

class TcpServer;
class TcpManager;

class TcpWidget : public QWidget
{
    Q_OBJECT

public:
    explicit TcpWidget(QWidget *parent = nullptr);
    ~TcpWidget();

    void SendDataToLaser(const QString &strSN, const QString& strData);

protected:
    void initTcpSertver();
    void closeServer();
    void sendCfgToLaser(const QString& strSN, const QString &strCfg);
private slots:
    void on_rdBtnServer_clicked();

    void on_rdBtnClient_clicked();

    void on_btnStart_clicked();

    void onClientConnected(qintptr handle, QTcpSocket *socket);
    void onClientDisconnected(qintptr handle);
    void on_btnStop_clicked();

    void on_btnSeverSend_clicked();

    void on_btnParseSend_clicked();

    void on_btnConnect_clicked();
    void on_btnDisContServer_clicked();
    void on_btnClientSend_clicked();
    void onConnected();
    void onDisconncted();
    void onClientReadData(QString strData);
    void onServerReadData(qintptr handle, QTcpSocket *socket);


private:
    Ui::TcpWidget *ui;

    TcpServer *tcp_server_;
    bool m_isListening;
    QMap<int,QTcpSocket*> m_socketMap;
    std::unique_ptr<TcpManager> m_pTcpManager;
};

#endif // TCPWIDGET_H
