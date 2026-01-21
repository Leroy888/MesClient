#ifndef XMLPARSER_H
#define XMLPARSER_H

#include <QObject>

class XmlParser
{
public:
    XmlParser();

    static void parseData(const QString& strData, const QString& strKey, QString& strValue);
};

#endif // XMLPARSER_H
