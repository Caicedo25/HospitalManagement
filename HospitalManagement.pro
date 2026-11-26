QT += core gui widgets sql

TARGET = HospitalManagement
TEMPLATE = app

CONFIG += c++11

DEFINES += QT_DEPRECATED_WARNINGS

SOURCES += \
    main.cpp \
    dbmanager.cpp \
    loginwidget.cpp \
    mainwindow.cpp \
    patientpage.cpp \
    patienteditdialog.cpp \
    doctorpage.cpp \
    departmentpage.cpp \
    historypage.cpp

HEADERS += \
    dbmanager.h \
    loginwidget.h \
    mainwindow.h \
    patientpage.h \
    patienteditdialog.h \
    doctorpage.h \
    departmentpage.h \
    historypage.h

# QMYSQL 驱动插件与 MySQL 客户端库随程序部署（见本目录 plugins / libmysql.dll）
