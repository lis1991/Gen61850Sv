#-------------------------------------------------
#
# Project created by QtCreator 2013-05-13T16:17:56
#
#-------------------------------------------------

QT += core gui network testlib widgets printsupport
QT += svg

#VERSION = 1.5.0a
#DEFINES += VERSION=\\\"$$VERSION\\\"

#CONFIG += testlib debug
QMAKE_CXXFLAGS += -O2 #-Wno-write-strings -std=gnu++0x

TARGET = GenSv

win32: INCLUDEPATH += WinPCap/Include \
    qwt/src
linux: INCLUDEPATH += qwt/src

# GetAdaptersAddresses (helpers.cpp: adapterGuidByMac - GUID адаптера по MAC,
# на Win10/11 имя от Qt для Wi-Fi не GUID)
win32: LIBS += -lIphlpapi

# GSL (Guidelines Support Library): заголовки лежат в репозитории (third_party),
# этап 4 из ANALYSIS.md - gsl::span/not_null/finally
INCLUDEPATH += third_party/gsl/include

#TEMPLATE = app


SOURCES += \
    capture.cpp \
    channel.cpp \
    editwnd.cpp \
    EthernetHeader.cpp \
    generator.cpp \
    genParams.cpp \
    helpers.cpp \
    main.cpp \
    mainwindow.cpp \
    sidetabs.cpp \
    PlotCurve.cpp \
    scpi.cpp \
    settings.cpp \
    ShapeDefine.cpp \
    ShapeDisplay.cpp \
    splash.cpp \
    SVPacket.cpp \
    SyncObject.cpp \
    TcpServer.cpp \
    TLV.cpp \
    VirtualKeyboard.cpp

HEADERS  += \
    capture.h \
    channel.h \
    editwnd.h \
    EthernetHeader.h \
    generator.h \
    genParams.h \
    helpers.h \
    mainwindow.h \
    sidetabs.h \
    PlotCurve.h \
    scpi.h \
    settings.h \
    ShapeDefine.h \
    ShapeDisplay.h \
    splash.h \
    SVDecoded.h \
    SVPacket.h \
    SyncObject.h \
    TcpServer.h \
    TLV.h \
    VirtualKeyboard.h


FORMS    += mainwindow.ui \
    channel.ui \
    editwnd.ui \
    VirtualKeyboard.ui \
    ShapeDisplay.ui \
    ShapeDefine.ui \
    splash.ui

win32: LIBS += -L/work_projects/GenSv/WinPCap/Lib -lwpcap \
    -L/work_projects/GenSv/qwt/Lib -lqwtd
#linux: LIBS += -lpcap -L~/work_projects/GenSv/trunk/qwt/lib -lqwt
linux: LIBS += -lpcap -Lqwt/lib -lqwt

TRANSLATIONS   = GenSV_en.ts \
GenSV_ru.ts

RESOURCES = GenSv.qrc

# Иконка GenSV.exe (qmake сам сгенерирует .rc для MSVC)
win32: RC_ICONS = GenSV.ico
