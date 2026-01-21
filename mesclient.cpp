#include "mesclient.h"
#include "ui_mesclient.h"

#include <QSettings>
#include <QMessageBox>
#include <QClipboard>
#include <QApplication>
#include <QFileDialog>
#include <QDateTime>
#include <QDebug>
#include <QUrl>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QRegularExpression>
#include <QFile>
#include <QStringLiteral>
#include "TcpServer.h"
#include "TcpManager.h"
#include "SettingConfig.h"

void MESClient::quickParse(const QString& xmlString, QString& strCfg) {
    // 使用正则表达式直接提取JSON部分
    QRegularExpression regex("<string[^>]*>(.*)</string>");
    QRegularExpressionMatch match = regex.match(xmlString);
    ui->textEditTcp->append(QStringLiteral("开始解析query返回数据"));
    if (match.hasMatch()) {
        QString jsonString = match.captured(1);
        jsonString.remove("\\");
        jsonString.remove(jsonString.length() - 3, 1);
        qDebug()<<"jsonString:"<<jsonString;

        QJsonDocument jsonDoc = QJsonDocument::fromJson(jsonString.toUtf8());
        if (!jsonDoc.isNull()) {
            qDebug()<<"start parse json string";
            QJsonObject jsonObj = jsonDoc.object();

            QString result = jsonObj["Result"].toString();
            qDebug()<<"result:"<<result;
            QJsonArray infoArray = jsonObj["Info"].toArray();

            if (!infoArray.isEmpty()) {
                QString msg = infoArray[0].toObject()["msg"].toString();
                qDebug() << "Result:" << result;
                qDebug() << "Full Message:" << msg;
                QStringList pairs = msg.split(";");
                for (const QString& pair : pairs) {
                    if (pair.contains("=")) {
                        int eqPos = pair.indexOf("=");
                        QString key = pair.left(eqPos).trimmed();
                        QString value = pair.mid(eqPos + 1).trimmed();
                        if(key == "config")
                            strCfg = value.left(8);
                        qDebug() << key << "->" << value;
                    }
                }
                qDebug()<<"fuck config="<<strCfg;
                ui->textEditTcp->append("config=" + strCfg);
            }
        }
        else
        {
            ui->textEditTcp->append(QStringLiteral("string数据不是josn格式"));;
        }
    }
    else
    {
        ui->textEditTcp->append(QStringLiteral("没有查到匹配的数据"));
        qDebug()<<"quick parse failed";
    }
}

MESClient::MESClient(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::MESClient)
    , curlProcess(new QProcess(this))
    , currentRequestType("")
    , m_isListening(false)
{
    ui->setupUi(this);

    setupConnections();
    loadSettings();
    applyDefaultSettings();

    // 连接curl进程信号
    connect(curlProcess, &QProcess::readyReadStandardOutput,
            this, &MESClient::onCurlProcessOutput);
    connect(curlProcess, &QProcess::readyReadStandardError,
            this, &MESClient::onCurlProcessError);
    connect(curlProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &MESClient::onCurlProcessFinished);


    initUi();
    initTcpSertver();

    setWindowTitle(QStringLiteral("MES通讯客户端 v2.0"));
}

MESClient::~MESClient()
{
    closeServer();
    delete ui;
}

void MESClient::initTcpSertver()
{
    m_pTcpManager = std::make_unique<TcpManager>();
    connect(m_pTcpManager.get(), &TcpManager::sigConnected, this, &MESClient::onConnected);
    connect(m_pTcpManager.get(), &TcpManager::sigDisconnected, this, &MESClient::onDisconncted);
    connect(m_pTcpManager.get(), &TcpManager::sigReadData, this, &MESClient::onClientReadData);

    connect(this, SIGNAL(ServerRecved(qintptr,QTcpSocket*,QByteArray)), this, SLOT(ServerRecvedSlot(qintptr,QTcpSocket*,QByteArray)));
    connect(this, SIGNAL(readyReadData(qintptr, QTcpSocket*)),this,SLOT(onServerReadData(qintptr,QTcpSocket*)));

    tcp_server_ = new TcpServer(this);
    connect(tcp_server_, &TcpServer::ClientConnected, this, &MESClient::ClientConnected);//监听
    connect(tcp_server_, &TcpServer::ClientDisconnected, this, &MESClient::ClientDisconnected);//监听
}

void MESClient::setupConnections()
{
    // Query按钮
    connect(ui->queryButton, &QPushButton::clicked, this, &MESClient::onQueryClicked);
    connect(ui->querySelectAllBtn, &QPushButton::clicked, this, &MESClient::onQuerySelectAllClicked);

    // ADD按钮
    connect(ui->addButton, &QPushButton::clicked, this, &MESClient::onAddClicked);

    // 设置按钮
    connect(ui->saveSettingsButton, &QPushButton::clicked, this, &MESClient::onSaveSettings);

    // CURL调试按钮
    connect(ui->btnCurlTestQuery, &QPushButton::clicked, this, &MESClient::onCurlTestClicked);
    connect(ui->btnCurlTestAdd, &QPushButton::clicked, this, &MESClient::onCurlAddClicked);
    connect(ui->btnSendCustomCurl, &QPushButton::clicked, this, &MESClient::onSendCustomCurl);
    connect(ui->btnClearCurlLog, &QPushButton::clicked, this, &MESClient::onClearCurlLog);
    connect(ui->btnCopyCurlCommand, &QPushButton::clicked, this, &MESClient::onCopyCurlCommand);
}

void MESClient::loadSettings()
{
    QSettings settings("MESClient", "Settings_v2.0");

    ui->urlLineEdit->setText(
        settings.value("mes_url", "http://10.197.5.100/LinkSF/LinkSF.asmx").toString()
        );
    ui->defaultSnLineEdit->setText(settings.value("default_sn", "").toString());
    ui->defaultLineLineEdit->setText(settings.value("default_line", "BU18-NBA01").toString());
    ui->defaultStationLineEdit->setText(settings.value("default_station", "Link Motor").toString());
    ui->defaultAppComboBox->setCurrentText(settings.value("default_app", "PTL").toString());
    ui->defaultFieldLineEdit->setText(settings.value("default_field", "001").toString());
    ui->defaultCarrierLineEdit->setText(settings.value("default_carrier", "001").toString());
    ui->defaultFixidLineEdit->setText(settings.value("default_fixid", "001").toString());
}

void MESClient::applyDefaultSettings()
{
    // Query页面
    if (ui->querySnLineEdit->text().isEmpty()) {
        ui->querySnLineEdit->setText(ui->defaultSnLineEdit->text());
    }
    if (ui->queryLineLineEdit->text().isEmpty()) {
        ui->queryLineLineEdit->setText(ui->defaultLineLineEdit->text());
    }
    if (ui->queryStationLineEdit->text().isEmpty()) {
        ui->queryStationLineEdit->setText(ui->defaultStationLineEdit->text());
    }
    ui->queryAppComboBox->setCurrentText(ui->defaultAppComboBox->currentText());
    if (ui->queryFixidLineEdit->text().isEmpty()) {
        ui->queryFixidLineEdit->setText(ui->defaultFixidLineEdit->text());
    }

    // ADD页面
    if (ui->addSnLineEdit->text().isEmpty()) {
        ui->addSnLineEdit->setText(ui->defaultSnLineEdit->text());
    }
    if (ui->addLineLineEdit->text().isEmpty()) {
        ui->addLineLineEdit->setText(ui->defaultLineLineEdit->text());
    }
    if (ui->addStationLineEdit->text().isEmpty()) {
        ui->addStationLineEdit->setText(ui->defaultStationLineEdit->text());
    }
    ui->addAppComboBox->setCurrentText(ui->defaultAppComboBox->currentText());
    if (ui->addFieldLineEdit->text().isEmpty()) {
        ui->addFieldLineEdit->setText(ui->defaultFieldLineEdit->text());
    }
    if (ui->addCarrierLineEdit->text().isEmpty()) {
        ui->addCarrierLineEdit->setText(ui->defaultCarrierLineEdit->text());
    }
    if (ui->addFixidLineEdit->text().isEmpty()) {
        ui->addFixidLineEdit->setText(ui->defaultFixidLineEdit->text());
    }
}

// ==================== Query相关 ====================
void MESClient::onQueryClicked()
{
    QString jsonData = buildQueryJson();
    if (jsonData.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("警告"), QStringLiteral("请填写必填参数！"));
        return;
    }

    ui->queryTextEdit->setPlainText(jsonData);

    // 使用CURL发送
    currentRequestType = "query";
    runCurlCommand(jsonData, "query");
}

void MESClient::onQuerySelectAllClicked()
{
    ui->checkRoutingCheckBox->setChecked(true);
    ui->complistCheckBox->setChecked(true);
    ui->fgsnCheckBox->setChecked(true);
    ui->configCheckBox->setChecked(true);
    ui->modelCheckBox->setChecked(true);
    ui->custPnCheckBox->setChecked(true);
    ui->stageCheckBox->setChecked(true);
    ui->checkcompCheckBox->setChecked(true);
    ui->compilerCheckBox->setChecked(true);
    ui->chkBox_LaserTmp->setChecked(true);
}

QString MESClient::buildQueryJson()
{
    // 检查必填字段
    if (ui->querySnLineEdit->text().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("警告"), QStringLiteral("SN不能为空！ "));
        return QString();
    }

    if (ui->queryBarcodeLineEdit->text().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("警告"), QStringLiteral("Barcode不能为空！"));
        return QString();
    }

    // 手动构建JSON字符串，确保顺序正确
    QString jsonStr = "[{";

    // 1. sn（必须第一位）
    jsonStr += QString("\"sn\":\"%1\",").arg(ui->querySnLineEdit->text());

    // 2. line
    jsonStr += QString("\"line\":\"%1\",").arg(ui->queryLineLineEdit->text());

    // 3. station
    jsonStr += QString("\"station\":\"%1\",").arg(ui->queryStationLineEdit->text());

    // 4. app
    jsonStr += QString("\"app\":\"%1\",").arg(ui->queryAppComboBox->currentText());

    // 5. fixid
    jsonStr += QString("\"fixid\":\"%1\",").arg(ui->queryFixidLineEdit->text());

    // 6. barcode
    jsonStr += QString("\"barcode\":\"%1\",").arg(ui->queryBarcodeLineEdit->text());

    // 7. p - 构建参数
    QStringList pParams;
    if (ui->checkRoutingCheckBox->isChecked()) pParams << "checkrouting";
    if (ui->complistCheckBox->isChecked()) pParams << "Complist";
    if (ui->fgsnCheckBox->isChecked()) pParams << "fgsn";
    if (ui->configCheckBox->isChecked()) pParams << "config";
    if (ui->modelCheckBox->isChecked()) pParams << "model";
    if (ui->custPnCheckBox->isChecked()) pParams << "cust_pn";
    if (ui->stageCheckBox->isChecked()) pParams << "STAGE";
    if (ui->checkcompCheckBox->isChecked()) pParams << "checkcomp";
    if (ui->compilerCheckBox->isChecked()) pParams << "compiler";
    if (ui->chkBox_LaserTmp->isChecked()) pParams << "LaserTemplate";

    // 自定义参数
    QString customParams = ui->queryCustomParamsLineEdit->text().trimmed();
    if (!customParams.isEmpty()) {
        QStringList customList = customParams.split(',', Qt::SkipEmptyParts);
        for (const QString &param : std::as_const(customList)) {
            pParams << param.trimmed();
        }
    }

    if (pParams.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("警告"), QStringLiteral("请至少选择一个P参数！"));
        return QString();
    }

    jsonStr += QString("\"p\":\"%1\",").arg(pParams.join(","));

    // 8. carrier（最后一位）
    QString carrier = ui->queryCarrierLineEdit->text();
    jsonStr += QString("\"carrier\":\"%1\"").arg(carrier.isEmpty() ? "" : carrier);

    jsonStr += "}]";

    // 验证JSON格式
    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(jsonStr.toUtf8(), &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        QMessageBox::warning(this, QStringLiteral("JSON格式错误"), parseError.errorString());
        return QString();
    }

    qDebug() << QStringLiteral("手动构建的JSON:") << jsonStr;
    return doc.toJson(QJsonDocument::Compact);
}

// ==================== ADD相关 ====================
void MESClient::onAddClicked()
{
    QString jsonData = buildAddJson();
    if (jsonData.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("警告"), QStringLiteral("请填写必填参数！"));
        return;
    }

    ui->addTextEdit->setPlainText(jsonData);

    // 使用CURL发送
    currentRequestType = "add";
    runCurlCommand(jsonData, "add");
}

QString MESClient::buildAddJson()
{
    if (ui->addSnLineEdit->text().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("警告"), QStringLiteral("SN不能为空！"));
        return QString();
    }

    QJsonObject jsonObj;

    // ADD的参数顺序可能与Query不同，但这里我们保持ADD的原有顺序
    jsonObj["sn"] = ui->addSnLineEdit->text();
    jsonObj["line"] = ui->addLineLineEdit->text();
    jsonObj["station"] = ui->addStationLineEdit->text();
    jsonObj["app"] = ui->addAppComboBox->currentText();
    jsonObj["field"] = ui->addFieldLineEdit->text();

    if (!ui->addBarcodeLineEdit->text().isEmpty()) {
        jsonObj["barcode"] = ui->addBarcodeLineEdit->text();
    }

    jsonObj["carrier"] = ui->addCarrierLineEdit->text();
    jsonObj["fixid"] = ui->addFixidLineEdit->text();

    if (!ui->addErrcodeLineEdit->text().isEmpty()) {
        jsonObj["errcode"] = ui->addErrcodeLineEdit->text();
    }

    // ADD的P参数
    QStringList pParams;
    if (ui->addCheckRoutingCheckBox->isChecked()) {
        pParams << "checkrouting";
    }

    // 自定义参数
    QString customParams = ui->addCustomParamsLineEdit->text().trimmed();
    if (!customParams.isEmpty()) {
        QStringList customList = customParams.split(',', Qt::SkipEmptyParts);
        pParams.append(customList);
    }

    if (!pParams.isEmpty()) {
        jsonObj["p"] = pParams.join(",");
    }

    QJsonArray jsonArray;
    jsonArray.append(jsonObj);

    QJsonDocument doc(jsonArray);
    return doc.toJson(QJsonDocument::Compact);
}

// ==================== 设置相关 ====================
void MESClient::onSaveSettings()
{
    QSettings settings("MESClient", "Settings_v2.0");

    settings.setValue("mes_url", ui->urlLineEdit->text());
    settings.setValue("default_sn", ui->defaultSnLineEdit->text());
    settings.setValue("default_line", ui->defaultLineLineEdit->text());
    settings.setValue("default_station", ui->defaultStationLineEdit->text());
    settings.setValue("default_app", ui->defaultAppComboBox->currentText());
    settings.setValue("default_field", ui->defaultFieldLineEdit->text());
    settings.setValue("default_carrier", ui->defaultCarrierLineEdit->text());
    settings.setValue("default_fixid", ui->defaultFixidLineEdit->text());

    QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("设置已保存！"));
    applyDefaultSettings();
}

// ==================== CURL调试相关 ====================
void MESClient::onCurlTestClicked()
{
    logMessage(QStringLiteral("=== CURL Query测试 ==="));

    // 构建测试JSON
    QJsonObject testObj;
    testObj["sn"] = "GY6CG01HQ1CV";
    testObj["line"] = "A01-2FAS-01";
    testObj["station"] = "Check comp1";
    testObj["app"] = "PTL";
    testObj["fixid"] = "001";
    testObj["barcode"] = "BC SEAL|717011700SMSE300A+0112B01C01D12"; // 修正了barcode格式
    testObj["p"] = "checkcomp,compiler";
    testObj["carrier"] = "";

    QJsonArray jsonArray;
    jsonArray.append(testObj);
    QJsonDocument doc(jsonArray);
    QString jsonData = doc.toJson(QJsonDocument::Compact);

    ui->curlCommandTextEdit->setPlainText(jsonData);

    currentRequestType = "test_query";
    runCurlCommand(jsonData, "test_query");
}

void MESClient::onCurlAddClicked()
{
    logMessage(QStringLiteral("=== CURL ADD测试 ==="));

    // 构建测试JSON
    QJsonObject testObj;
    testObj["sn"] = "GY6CG01HQ1CV";
    testObj["line"] = "A01-2FAS-01";
    testObj["station"] = "Check comp1";
    testObj["app"] = "PTL";
    testObj["field"] = "001";
    testObj["barcode"] = "BC SEAL|717011700SMSE300A+0112B01C01D12"; // 修正了barcode格式
    testObj["carrier"] = "";
    testObj["fixid"] = "001";

    QJsonArray jsonArray;
    jsonArray.append(testObj);
    QJsonDocument doc(jsonArray);
    QString jsonData = doc.toJson(QJsonDocument::Compact);

    ui->curlCommandTextEdit->setPlainText(jsonData);

    currentRequestType = "test_add";
    runCurlCommand(jsonData, "test_add");
}

void MESClient::onSendCustomCurl()
{
    logMessage(QStringLiteral("=== 发送自定义CURL请求 ==="));

    QString inputText = ui->curlCommandTextEdit->toPlainText().trimmed();
    if (inputText.isEmpty()) {
        logError(QStringLiteral("请输入JSON数据或CURL命令"));
        return;
    }

    QString jsonData;

    // 判断输入的是JSON还是完整CURL命令
    if (inputText.startsWith("curl ")) {
        // 完整CURL命令
        logMessage(QStringLiteral("检测到完整CURL命令，直接执行..."));

        // 这里简化处理，直接使用系统调用
        QString command = inputText;
        curlProcess->start("bash", QStringList() << "-c" << command);
        return;
    } else {
        // JSON数据
        jsonData = inputText;
    }

    currentRequestType = "custom";
    runCurlCommand(jsonData, "custom");
}

void MESClient::onClearCurlLog()
{
    ui->curlLogTextEdit->clear();
    logMessage(QStringLiteral("CURL日志已清除"));
}

void MESClient::onCopyCurlCommand()
{
    QString method = "";
    if (currentRequestType.contains("query")) {
        method = "query";
    } else if (currentRequestType.contains("add")) {
        method = "add";
    }

    QString jsonData = ui->curlCommandTextEdit->toPlainText().trimmed();
    QString curlCommand = buildCurlCommand(jsonData, method);

    if (!curlCommand.isEmpty()) {
        QClipboard *clipboard = QApplication::clipboard();
        clipboard->setText(curlCommand);
        logSuccess(QStringLiteral("CURL命令已复制到剪贴板"));
    }
}

// ==================== 关键修复函数 ====================

QString MESClient::formatJsonForUrl(const QString &jsonData)
{
    // 对JSON进行URL编码，但保留必要的字符
    QString encoded = QUrl::toPercentEncoding(jsonData);
    // 替换空格为+
    encoded.replace("%20", "+");
    return encoded;
}

QString MESClient::buildCurlCommand(const QString &jsonData, const QString &method)
{
    if (jsonData.isEmpty()) {
        return "";
    }

    QString url = ui->urlLineEdit->text();
    if (url.isEmpty()) {
        url = "http://10.197.5.100/LinkSF/LinkSF.asmx";
    }

    // 关键修复：根据方法添加不同的路径
    if (method == "query" || method == "test_query") {
        url += "/Query";
    } else if (method == "add" || method == "test_add") {
        url += "/ADD";
    }

    // 关键修复：使用表单格式，对JSON进行编码
    QString encodedJson = formatJsonForUrl(jsonData);

    // 构建curl命令
    QString curlCommand = QString("curl -v -X POST \\\n")
                          + QString("  \"%1\" \\\n").arg(url)
                          + QString("  -H \"Content-Type: application/x-www-form-urlencoded\" \\\n")
                          + QString("  -d \"json=%1\"").arg(encodedJson);

    logMessage(QStringLiteral("生成的CURL命令:"));
    logMessage(curlCommand);

    return curlCommand;
}

QString MESClient::runCurlCommand(const QString &jsonData, const QString &requestType)
{
    if (jsonData.isEmpty()) {
        logError(QStringLiteral("JSON数据为空"));
        return "";
    }

    QString url = ui->urlLineEdit->text();
    if (url.isEmpty()) {
        url = "http://10.197.5.100/LinkSF/LinkSF.asmx";
    }

    // 关键修复：根据请求类型添加路径
    if (requestType == "query" || requestType == "test_query") {
        url += "/Query";
    } else if (requestType == "add" || requestType == "test_add") {
        url += "/ADD";
    }

    logMessage(QStringLiteral("发送请求到: %1").arg(url));
    logMessage(QStringLiteral("请求数据:"));
    logMessage(jsonData);

    // 关键修复：使用表单格式
    QStringList arguments;
    arguments << "-v"                    // 详细输出
              << "-X" << "POST"          // POST方法
              << url                     // URL
              << "-H" << "Content-Type: application/x-www-form-urlencoded"  // 表单格式头
              << "-d" << QString("json=%1").arg(formatJsonForUrl(jsonData));  // 表单数据

    // 显示执行的命令
    QString fullCommand = "curl " + arguments.join(" ");
    logMessage(QStringLiteral("执行命令:"));
    logMessage(fullCommand);

    // 启动curl进程
    curlProcess->start("curl", arguments);
    curlProcess->waitForStarted();

    return fullCommand;
}

// ==================== CURL进程信号处理 ====================
void MESClient::onCurlProcessOutput()
{
    QByteArray output = curlProcess->readAllStandardOutput();
    if (!output.isEmpty()) {
        QString outputStr = QString::fromUtf8(output);
        ui->curlLogTextEdit->append(outputStr);

        // 如果是Query或ADD请求，也更新对应页面的响应框
        if (currentRequestType == "query" || currentRequestType == "test_query")
        {
            ui->responseTextEdit->setPlainText(outputStr);
            QString strCfg;
            quickParse(outputStr, strCfg);
            if(strCfg.isEmpty())
            {
                QMessageBox::information(this, QStringLiteral("错误"), QStringLiteral("query数据解析失败"));
            }
            else
            {
                sendCfgToLaser(strCfg);
            }
        }
        else if (currentRequestType == "add" || currentRequestType == "test_add")
        {
            ui->addResponseTextEdit->setPlainText(outputStr);
            if(!parseAddData(outputStr))
            {
                QMessageBox::information(this, QStringLiteral("错误"), QStringLiteral("Add结果错误"));
            }
        }
    }
}

void MESClient::onCurlProcessError()
{
    QByteArray error = curlProcess->readAllStandardError();
    if (!error.isEmpty()) {
        QString errorStr = QString::fromUtf8(error);
        ui->curlLogTextEdit->append(errorStr);

        // 提取HTTP状态码
        if (errorStr.contains("HTTP/")) {
            logMessage(QStringLiteral("HTTP响应:"));
            logMessage(errorStr);
        }
    }
}

void MESClient::onCurlProcessFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    Q_UNUSED(exitStatus);

    logMessage(QStringLiteral("CURL进程结束，退出码: %1").arg(exitCode));

    if (exitCode == 0) {
        logSuccess(" 请求执行成功");

        // 根据请求类型显示消息
        // if (currentRequestType == "query" || currentRequestType == "test_query") {
        //     QMessageBox::information(this, QStringLiteral("成功"), QStringLiteral("Query请求发送成功！"));
        // } else if (currentRequestType == "add" || currentRequestType == "test_add") {
        //     QMessageBox::information(this, QStringLiteral("成功"), QStringLiteral("ADD请求发送成功！"));
        // }
    } else {
        logError(QStringLiteral(" 请求执行失败，退出码: %1").arg(exitCode));

        // 根据退出码提供错误信息
        QString errorMsg;
        switch (exitCode) {
        case 6: errorMsg = QStringLiteral("无法解析主机名"); break;
        case 7: errorMsg = QStringLiteral("连接被拒绝"); break;
        case 28: errorMsg = QStringLiteral("操作超时"); break;
        default: errorMsg = QStringLiteral("CURL命令执行失败"); break;
        }

        QMessageBox::warning(this, QStringLiteral("错误"), errorMsg);
    }
}

// ==================== 日志函数 ====================
void MESClient::logMessage(const QString &message)
{
    QString timestamp = QDateTime::currentDateTime().toString("hh:mm:ss.zzz");
    ui->curlLogTextEdit->append(QString("[%1] %2").arg(timestamp).arg(message));
}

void MESClient::logError(const QString &error)
{
    QString timestamp = QDateTime::currentDateTime().toString("hh:mm:ss.zzz");
    ui->curlLogTextEdit->append(QString("[%1]  %2").arg(timestamp).arg(error));
}

void MESClient::logSuccess(const QString &message)
{
    QString timestamp = QDateTime::currentDateTime().toString("hh:mm:ss.zzz");
    ui->curlLogTextEdit->append(QString("[%1]  %2").arg(timestamp).arg(message));
}

void MESClient::on_pushButton_clicked()
{
    // 清空所有输入框
    ui->querySnLineEdit->clear();
    ui->queryBarcodeLineEdit->clear();
    ui->queryCarrierLineEdit->clear();
    ui->queryCustomParamsLineEdit->clear();

    ui->addSnLineEdit->clear();
    ui->addBarcodeLineEdit->clear();
    ui->addCarrierLineEdit->clear();
    ui->addCustomParamsLineEdit->clear();
    ui->addErrcodeLineEdit->clear();

    ui->curlCommandTextEdit->clear();

    // 恢复默认设置
    applyDefaultSettings();

    QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("已清除所有输入框内容"));
}

void MESClient::on_rdBtnServer_clicked()
{
    ui->stackedWidget->setCurrentIndex(0);
}


void MESClient::on_rdBtnClient_clicked()
{
    ui->stackedWidget->setCurrentIndex(1);
}


void MESClient::on_btnStart_clicked()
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
    ui->btnDisConnect->setVisible(true);
}


void MESClient::on_btnDisConnect_clicked()
{
    closeServer();
    ui->btnStart->setVisible(true);
    ui->btnDisConnect->setVisible(false);
}


void MESClient::on_btnConnect_clicked()
{
    m_pTcpManager->ConnectToHost(ui->lineEdit_clientIP->text(), ui->lineEdit_ClientPort->text().toInt());
}


void MESClient::on_btnDisContServer_clicked()
{
    m_pTcpManager->DisconnectFromHost();
}


void MESClient::on_btnSeverSend_clicked()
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


void MESClient::on_btnClientSend_clicked()
{
    m_pTcpManager->SendCommand(ui->lineEditClientData->text());
}

void MESClient::onConnected()
{
    ui->textEditTcp->append(QStringLiteral("连接成功"));
    ui->btnConnect->setVisible(false);
    ui->btnDisContServer->setVisible(true);
}

void MESClient::onDisconncted()
{
    ui->textEditTcp->append(QStringLiteral("断开连接"));
    ui->btnConnect->setVisible(true);
    ui->btnDisContServer->setVisible(false);
}

void MESClient::onClientReadData(QString strData)
{
    ui->textEditTcp->append(QStringLiteral("收到服务端返回的数据：") + strData);
}

void MESClient::onServerReadData(qintptr handle, QTcpSocket *socket)
{
    QByteArray byteArray = socket->readAll();

    ui->textEditTcp->append(QStringLiteral("收到客户端返回的数据11：") + byteArray);
}

void MESClient::ServerRecvedSlot(qintptr handle, QTcpSocket *socket, const QByteArray &data)
{
    // Q_UNUSED(handle);
    // //   qDebug()<<"fuck address = "<<socket->peerAddress().toString()<<socket->peerPort()<<data;
    // QString send_data = QString("%1 %2").
    //                     arg(socket->peerAddress().toString()).
    //                     arg(socket->peerPort());
    // ui->textEditTcp->append(QStringLiteral("收到客户端返回的数据") + send_data);
}

void MESClient::initUi()
{
    StMesParams mesParams = SettingConfig::GetInstance().GetMesParams();
    ui->queryAppComboBox->setCurrentText(mesParams.strApp);
    ui->queryLineLineEdit->setText(mesParams.strLine);
    ui->queryBarcodeLineEdit->setText(mesParams.strBarCode);
    ui->queryCarrierLineEdit->setText(mesParams.strCarrier);
    ui->queryFixidLineEdit->setText(mesParams.strFixID);
    ui->queryStationLineEdit->setText(mesParams.strStation);

    ui->addAppComboBox->setCurrentText(mesParams.strApp);
    ui->addLineLineEdit->setText(mesParams.strLine);
    ui->addBarcodeLineEdit->setText(mesParams.strBarCode);
    ui->addCarrierLineEdit->setText(mesParams.strCarrier);
    ui->addFixidLineEdit->setText(mesParams.strFixID);
    ui->addStationLineEdit->setText(mesParams.strStation);

    ui->chkBox_LaserTmp->setChecked(mesParams.LaserTemplate);
    ui->checkRoutingCheckBox->setChecked(mesParams.checkrouting);
    ui->complistCheckBox->setChecked(mesParams.complist);
    ui->fgsnCheckBox->setChecked(mesParams.fgsn);
    ui->configCheckBox->setChecked(mesParams.config);
    ui->modelCheckBox->setChecked(mesParams.model);
    ui->custPnCheckBox->setChecked(mesParams.cust_pn);
    ui->stageCheckBox->setChecked(mesParams.STAGE);
    ui->checkcompCheckBox->setChecked(mesParams.checkcomp);
    ui->compilerCheckBox->setChecked(mesParams.compiler);

    ui->btnDisConnect->setVisible(false);
    ui->btnDisContServer->setVisible(false);
}


void MESClient::ClientConnected(qintptr handle, QTcpSocket* socket)
{
    ui->textEditTcp->append(QStringLiteral("客户端已连接"));
    m_socketMap.insert(handle, socket);
    connect(socket, &QTcpSocket::readyRead,[=]() {
        emit readyReadData(handle, socket);
    });
}

void MESClient::ClientDisconnected(qintptr handle)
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

void MESClient::closeServer()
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

bool MESClient::parseAddData(const QString &strData)
{
    QJsonParseError jError;
    QJsonDocument jDoc = QJsonDocument::fromJson(strData.toUtf8(), &jError);
    if(jError.error != QJsonParseError::NoError)
        return false;
    QJsonObject jObj = jDoc.object();
    QString strRes = jObj.value("").toString();

    return "OK" == strRes;
}

void MESClient::sendCfgToLaser(const QString &strCfg)
{
    ui->textEditTcp->append(QStringLiteral("发送镭雕数据"));
    if(m_socketMap.isEmpty())
        return;
    QString strData = QString("E3_ChangeText SN " + ui->querySnLineEdit->text()) + "\r\n"
                      + QString("E3_ChangeText CFG " + strCfg) + "\r\n";

    m_socketMap.begin().value()->write(strData.toUtf8());
    ui->textEditTcp->append(strData);
}

bool MESClient::parseQueryData(const QString &strData, QString &strCfg)
{
    QJsonParseError jError;
    QJsonDocument jDoc = QJsonDocument::fromJson(strData.toUtf8(), &jError);
    if(jError.error != QJsonParseError::NoError)
        return false;
    QJsonObject jObj = jDoc.object();
    QJsonArray jArray = jObj.value("Info").toArray();
    if(jArray.isEmpty())
        return false;
    QJsonObject jInfoObj = jArray.at(0).toObject();
    QString strKey = "checkrouting";
    if(!ui->lineEdit_queryKey->text().isEmpty())
        strKey = ui->lineEdit_queryKey->text();
    QString strRes = jInfoObj.value(strKey).toString();
    if("OK" != strRes)
        return false;
    strCfg = jInfoObj.value("config").toString();

    return true;
}

bool MESClient::parseXmlData(const QString &strData, const QString &strKey, QString &strValue)
{
    QString strDD = "checkrouting=";
    int index = strData.indexOf("checkrouting=");
    QString strRes = strData.mid(index + strDD.length(), 2);
    ui->textEditTcp->append("##############################################");
    ui->textEditTcp->append(QStringLiteral("查找 checkrouting=") + strRes + " ,index=" + QString::number(index));
    qDebug()<<QStringLiteral("查找 checkrouting=") + strRes + " ,index=" + QString::number(index);
    if("OK" != strRes)
    {
        qDebug()<<"XXX";
      //  QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral(""));
        return false;
    }
    strDD = "config=";
    index = strData.indexOf("config=");
    QString strCfg = strData.mid(index + strDD.length(), 8);
    ui->textEditTcp->append(QStringLiteral("查找 config=") + strCfg + " ,index=" + QString::number(index));
    qDebug()<<QStringLiteral("find config=") + strCfg + " ,index=" + QString::number(index);
    strValue = strCfg;
    return true;
}

void MESClient::on_btnFind_clicked()
{

}

void MESClient::on_btnParseSend_clicked()
{
    QString strCfg;

    quickParse(ui->textEditTcp->toPlainText(), strCfg);
    sendCfgToLaser(strCfg);
}

void MESClient::on_btnSave_clicked()
{
    StMesParams mesParams;
    mesParams.strApp = ui->queryAppComboBox->currentText();
    mesParams.strLine = ui->queryLineLineEdit->text();
    mesParams.strBarCode = ui->queryBarcodeLineEdit->text();
    mesParams.strCarrier = ui->queryCarrierLineEdit->text();
    mesParams.strFixID = ui->queryFixidLineEdit->text();
    mesParams.strStation = ui->queryStationLineEdit->text();

    mesParams.LaserTemplate = ui->chkBox_LaserTmp->isChecked();
    mesParams.checkrouting = ui->checkRoutingCheckBox->isChecked();
    mesParams.complist = ui->complistCheckBox->isChecked();
    mesParams.fgsn = ui->fgsnCheckBox->isChecked();
    mesParams.config = ui->configCheckBox->isChecked();
    mesParams.model = ui->modelCheckBox->isChecked();
    mesParams.cust_pn  = ui->custPnCheckBox->isChecked();
    mesParams.STAGE  = ui->stageCheckBox->isChecked();
    mesParams.checkcomp = ui->checkcompCheckBox->isChecked();
    mesParams.compiler = ui->compilerCheckBox->isChecked();

    SettingConfig::GetInstance().SaveMesSettings(mesParams);

    initUi();
}

