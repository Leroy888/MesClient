#ifndef STRUCTHEADER_H
#define STRUCTHEADER_H

#include <QString>

struct StMesParams
{
    QString strLine;
    QString strStation;
    QString strApp;
    QString strFixID;
    QString strBarCode;
    QString strCarrier;

    bool checkrouting;
    bool complist;
    bool fgsn;
    bool config;
    bool model;
    bool cust_pn;
    bool STAGE;
    bool checkcomp;
    bool compiler;
    bool LaserTemplate;

    StMesParams()
    {
        checkrouting = true;
        complist = true;
        fgsn = true;
        config = true;
        model = true;
        cust_pn  = true;
        STAGE  = true;
        checkcomp = true;
        compiler = true;
        LaserTemplate = true;
    }
};

struct StAddParams
{
    StAddParams() {}
};

#endif // STRUCTHEADER_H
