#include "mainwindow.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    a.setStyle("fusion");

    MainWindow w;
    w.setWindowTitle(QString::fromUtf8("Excel/CSV数据绘图工具"));
    w.resize(1200, 800);
    w.show();
    return a.exec();
}
