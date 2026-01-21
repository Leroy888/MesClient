#ifndef MESCLIENT_H
#define MESCLIENT_H

#include <QWidget>
#include <QProcess>
#include <QTcpSocket>

class TcpServer;
class TcpManager;

QT_BEGIN_NAMESPACE
namespace Ui { class MESClient; }
QT_END_NAMESPACE

class MESClient : public QWidget
{
    Q_OBJECT

public:
    MESClient(QWidget *parent = nullptr);
    ~MESClient();

private slots:
    void onQueryClicked();
    void onQuerySelectAllClicked();
    void onAddClicked();
    void onSaveSettings();

    // CURL调试相关
    void onCurlTestClicked();
    void onCurlAddClicked();
    void onSendCustomCurl();
    void onClearCurlLog();
    void onCopyCurlCommand();

    // CURL进程信号
    void onCurlProcessOutput();
    void onCurlProcessError();
    void onCurlProcessFinished(int exitCode, QProcess::ExitStatus exitStatus);

    // 工具按钮
    void on_pushButton_clicked();

    void ClientConnected(qintptr handle, QTcpSocket *socket);
    void ClientDisconnected(qintptr handle);

    void on_rdBtnServer_clicked();

    void on_rdBtnClient_clicked();

    void on_btnStart_clicked();

    void on_btnDisConnect_clicked();

    void on_btnConnect_clicked();

    void on_btnDisContServer_clicked();

    void on_btnSeverSend_clicked();

    void on_btnClientSend_clicked();

    void onConnected();
    void onDisconncted();
    void onClientReadData(QString strData);
    void onServerReadData(qintptr handle, QTcpSocket *socket);
    void ServerRecvedSlot(qintptr handle, QTcpSocket *socket, const QByteArray &data);
    void on_btnFind_clicked();

    void on_btnParseSend_clicked();


    void on_btnSave_clicked();

private:
    void initUi();
    void initTcpSertver();
    void setupConnections();
    void loadSettings();
    void applyDefaultSettings();

    QString buildQueryJson();
    QString buildAddJson();

    QString buildCurlCommand(const QString &jsonData, const QString &method);
    QString runCurlCommand(const QString &jsonData, const QString &requestType);

    // 日志函数
    void logMessage(const QString &message);
    void logError(const QString &error);
    void logSuccess(const QString &message);

    QString formatJsonForUrl(const QString &jsonData);
    void closeServer();

    bool parseQueryData(const QString& strData, QString& strCfg);
    bool parseAddData(const QString& strData);
    void sendCfgToLaser(const QString& strCfg);
    void parseXmlJsonString(const QString& strData);

signals:
    void ServerRecved(qintptr, QTcpSocket*, const QByteArray &);
    void readyReadData(qintptr, QTcpSocket*);

private:
    Ui::MESClient *ui;
    QProcess *curlProcess;
    QString currentRequestType; // 记录当前请求类型

    TcpServer *tcp_server_;
    QMap<int,QTcpSocket*> m_socketMap;
    std::unique_ptr<TcpManager> m_pTcpManager;
    bool m_isListening;
    bool parseXmlData(const QString &strData, const QString &strKey, QString &strValue);
    void quickParse(const QString &xmlString, QString &strCfg);
};

#endif // MESCLIENT_H
