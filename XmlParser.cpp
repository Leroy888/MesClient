#include "XmlParser.h"
#include <QDebug>

XmlParser::XmlParser()
{

}

void XmlParser::parseData(const QString &strData, const QString &strKey, QString &strValue)
{
    int index = strData.indexOf("checkrouting=");
    QString strRes = strData.mid(index, 2);

    if("OK" != strRes)
    {
        qDebug()<<"";
    }
}
