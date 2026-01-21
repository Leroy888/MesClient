#include "SettingConfig.h"
#include <QApplication>
#include <QDomDocument>
#include <QTextStream>
#include <QDomText>
#include <QDebug>

#define ROOTNAME "settings"

SettingConfig &SettingConfig::GetInstance()
{
    static SettingConfig instance;
    return instance;
}

SettingConfig::SettingConfig()
{
    QString strFilePath = QString("%1/%2") .arg(QApplication::applicationDirPath(), ("settings.xml"));
    m_file.setFileName(strFilePath);
    readSettings();
}

StMesParams SettingConfig::GetMesParams() const
{
    return m_stMesParams;
}

void SettingConfig::SaveMesSettings(const StMesParams &stParams)
{
    m_stMesParams = stParams;
    if (!m_file.open(QFile::WriteOnly)) {
        return;
    }

    QDomDocument doc;
    doc.setContent(&m_file);
    m_file.close();
    QDomElement root = doc.documentElement();
    if (root.isNull()) {
        root = doc.createElement(ROOTNAME);
        doc.appendChild(root);
    }

    const QStringList parentNodeList("Mes");
    QString strNodeName = "MesSetting";
    QMap<QString, QString> nodeAttributes;

    QDomElement parentNode = root;
    for (auto& strParentNode : parentNodeList)
    {
        QDomElement tmpNode = parentNode.firstChildElement(strParentNode);
        if (tmpNode.isNull())
        {
            tmpNode = doc.createElement(strParentNode);
            parentNode.appendChild(tmpNode);
        }
        parentNode = tmpNode;
    }

    QDomElement desNode = parentNode.firstChildElement(strNodeName);
    if (!desNode.isNull())
    {
        parentNode.removeChild(desNode);
    }

    addNode(doc, parentNode, "Line", stParams.strLine);
    addNode(doc, parentNode, "App", stParams.strApp);
    addNode(doc, parentNode, "BarCode", stParams.strBarCode);
    addNode(doc, parentNode, "Carrier", stParams.strCarrier);
    addNode(doc, parentNode, "FixID", stParams.strFixID);
    addNode(doc, parentNode, "Station", stParams.strStation);

    addNode(doc, parentNode, "LaserTemplate", QString::number(stParams.LaserTemplate));
    addNode(doc, parentNode, "STAGE", QString::number(stParams.STAGE));
    addNode(doc, parentNode, "checkcomp", QString::number(stParams.checkcomp));
    addNode(doc, parentNode, "checkrouting", QString::number(stParams.checkrouting));
    addNode(doc, parentNode, "compiler", QString::number(stParams.compiler));
    addNode(doc, parentNode, "complist", QString::number(stParams.complist));
    addNode(doc, parentNode, "config", QString::number(stParams.config));
    addNode(doc, parentNode, "cust_pn", QString::number(stParams.cust_pn));
    addNode(doc, parentNode, "fgsn", QString::number(stParams.fgsn));
    addNode(doc, parentNode, "model", QString::number(stParams.model));

    QMap<QString, QString>::const_iterator it = nodeAttributes.constBegin();
    while (it != nodeAttributes.constEnd())
    {
        QString ttt = it.value();
        desNode.setAttribute(it.key(), it.value());
        it++;
    }

    if (!m_file.open(QFile::WriteOnly | QFile::Truncate))
        return;
    QTextStream out(&m_file);
    out.setCodec("UTF-8");
    doc.save(out, 4, QDomNode::EncodingFromTextStream);
    m_file.close();
}

void SettingConfig::readSettings()
{
    if(!m_file.open(QIODevice::ReadOnly | QIODevice::Text))
        return;

    QDomDocument doc;
    doc.setContent(&m_file);
    m_file.close();

    QDomElement root = doc.documentElement();
    if (root.isNull())
        return;

    QDomElement  node = root.firstChildElement();
    while (!node.isNull()) {
        if (node.tagName() == "Mes") {
            for (int i = 0; i < node.childNodes().count(); ++i) {
                QDomElement child = node.childNodes().item(i).toElement();
                if(child.tagName() == "App")
                    m_stMesParams.strApp = child.text();
                if(child.tagName() == "BarCode")
                    m_stMesParams.strBarCode = child.text();
                if(child.tagName() == "Carrier")
                    m_stMesParams.strCarrier = child.text();
                if(child.tagName() == "FixID")
                    m_stMesParams.strFixID = child.text();
                if(child.tagName() == "Line")
                    m_stMesParams.strLine = child.text();
                if(child.tagName() == "Station")
                    m_stMesParams.strStation = child.text();

                if (child.tagName() == "LaserTemplate")
                    m_stMesParams.LaserTemplate = child.text().toInt();
                if (child.tagName() == "STAGE")
                    m_stMesParams.STAGE = child.text().toInt();
                if (child.tagName() == "checkcomp")
                    m_stMesParams.checkcomp = child.text().toInt();
                if (child.tagName() == "checkrouting")
                    m_stMesParams.checkrouting = child.text().toInt();
                if (child.tagName() == "compiler")
                    m_stMesParams.compiler = child.text().toInt();
                if (child.tagName() == "complist")
                    m_stMesParams.complist = child.text().toInt();
                if (child.tagName() == "config")
                    m_stMesParams.config = child.text().toInt();
                if (child.tagName() == "cust_pn")
                    m_stMesParams.cust_pn = child.text().toInt();
                if (child.tagName() == "fgsn")
                    m_stMesParams.fgsn = child.text().toInt();
                if(child.tagName() == "model")
                    m_stMesParams.model = child.text().toInt();
            }
        }
        node = node.nextSiblingElement();
    }
}

void SettingConfig::addNode(QDomDocument& doc, QDomElement &parentNode, const QString &strNodeName, const QString &strNodeValue)
{
    QDomElement desNode = parentNode.firstChildElement(strNodeName);
    if (!desNode.isNull())
    {
        parentNode.removeChild(desNode);
    }

    desNode = doc.createElement(strNodeName);
    QDomText textNode = doc.createTextNode(strNodeValue);
    desNode.appendChild(textNode);
    parentNode.appendChild(desNode);
}

void SettingConfig::saveNode(const QStringList& parentNodeList, const QString& strNodeName, const QString& strNodeValue, const QMap<QString, QString>& nodeAttributes)
{
    if (strNodeName.isEmpty() || !m_file.open(QFile::ReadWrite)) {
        return;
    }

    QDomDocument doc;
    doc.setContent(&m_file);
    m_file.close();
    QDomElement root = doc.documentElement();
    if (root.isNull()) {
        root = doc.createElement(ROOTNAME);
        doc.appendChild(root);
    }

    QDomElement parentNode = root;
    for (auto& strParentNode : parentNodeList)
    {
        QDomElement tmpNode = parentNode.firstChildElement(strParentNode);
        if (tmpNode.isNull())
        {
            tmpNode = doc.createElement(strParentNode);
            parentNode.appendChild(tmpNode);
        }
        parentNode = tmpNode;
    }

    QDomElement desNode = parentNode.firstChildElement(strNodeName);
    if (!desNode.isNull())
    {
        parentNode.removeChild(desNode);
    }
    desNode = doc.createElement(strNodeName);
    QDomText textNode = doc.createTextNode(strNodeValue);
    desNode.appendChild(textNode);
    parentNode.appendChild(desNode);

    QMap<QString, QString>::const_iterator it = nodeAttributes.constBegin();
    while (it != nodeAttributes.constEnd())
    {
        QString ttt = it.value();
        desNode.setAttribute(it.key(), it.value());
        it++;
    }

    if (!m_file.open(QFile::WriteOnly | QFile::Truncate))
        return;
    QTextStream out(&m_file);
    out.setCodec("UTF-8");
    doc.save(out, 4, QDomNode::EncodingFromTextStream);
    m_file.close();
}
