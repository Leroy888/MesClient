#include "mesclient.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    MESClient w;
    w.show();
    return a.exec();
}
