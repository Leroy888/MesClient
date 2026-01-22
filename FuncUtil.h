#ifndef FUNCUTIL_H
#define FUNCUTIL_H

#include <QString>

class FuncUtil
{
public:
    FuncUtil();

    static bool ParseQueryData(const QString& strData, QString& strCfg);
};

#endif // FUNCUTIL_H
