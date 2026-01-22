#ifndef MESCLIENT_H
#define MESCLIENT_H

#include <QWidget>
#include <QProcess>
#include <QTcpSocket>

class TcpServer;
class TcpManager;
class TcpWidget;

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

    void on_btnSave_clicked();

private:
    void initUi();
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

    TcpWidget* m_pTcpWidget;
};

#endif // MESCLIENT_H
