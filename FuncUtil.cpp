#include "FuncUtil.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

FuncUtil::FuncUtil()
{

}

bool FuncUtil::ParseQueryData(const QString &strData, QString &strCfg)
{
    QRegularExpression regex("<string[^>]*>(.*)</string>");
    QRegularExpressionMatch match = regex.match(strData);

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
            }
        }
        else
        {
            return false;
        }
    }
    else
    {
        return false;
        qDebug()<<"quick parse failed";
    }
    return true;
}
