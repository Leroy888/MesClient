#ifndef SETTINGCONFIG_H
#define SETTINGCONFIG_H

#include <QString>
#include <QFile>
#include <QMap>
#include <QStandardPaths>
#include <QDir>
#include <QDomDocument>
#include "StructHeader.h"


class SettingConfig
{
public:
    static SettingConfig& GetInstance();

    StMesParams GetMesParams() const;

    void SaveMesSettings(const StMesParams& stParams);

private:
    SettingConfig();
    SettingConfig(const SettingConfig& obj) = delete;
    SettingConfig& operator=(const SettingConfig& obj) = delete;
    SettingConfig(SettingConfig&& obj) = delete;
    SettingConfig& operator=(SettingConfig&& obj) = delete;

private:
    void readSettings();
    void addNode(QDomDocument& doc, QDomElement& parentNode, const QString& strNodeName, const QString& strNodeValue);
    void saveNode(const QStringList& parentNodeList, const QString& strNodeName, const QString& strNodeValue, const QMap<QString, QString>& nodeAttributes = QMap<QString, QString>());

private:
    QFile m_file;
    StMesParams m_stMesParams;
    double m_dSParaTime;
    double m_dWeldDistance;
    double m_dCheckDistance;

};

#endif // SETTINGCONFIG_H
