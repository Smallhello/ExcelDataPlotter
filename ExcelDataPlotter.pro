QT       += core gui widgets printsupport

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++11

TARGET = ExcelDataPlotter
TEMPLATE = app

DEFINES += QT_DEPRECATED_WARNINGS

INCLUDEPATH += $$PWD/QCustomPlot-source

HEADERS += \
    mainwindow.h \
    QCustomPlot-source/qcustomplot.h

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    QCustomPlot-source/qcustomplot.cpp

FORMS +=
