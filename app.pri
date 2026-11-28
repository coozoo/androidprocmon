# Everything of the program but main.cpp: shared by androidprocmon.pro and the UI tests

INCLUDEPATH += $$PWD/3rdparty/qcustomplot $$PWD $$PWD/src/ui/logcat $$PWD/src/ui/processes $$PWD/src/ui/monitors

include($$PWD/src/core/core.pri)

SOURCES += \
    $$PWD/3rdparty/qcustomplot/qcustomplot.cpp \
    $$PWD/mainwindow.cpp \
    $$PWD/adbviewer.cpp \
    $$PWD/qplaintexteditcursor.cpp \
    $$PWD/chartmanager.cpp \
    $$PWD/chartrealtime.cpp \
    $$PWD/maincontainer.cpp \
    $$PWD/adbexecute.cpp \
    $$PWD/settingswindow.cpp \
    $$PWD/src/ui/logcat/logcatview.cpp \
    $$PWD/src/ui/processes/processlistview.cpp \
    $$PWD/src/ui/monitors/topmonitorview.cpp \
    $$PWD/src/ui/monitors/dumpsysmonitorview.cpp

HEADERS  += \
    $$PWD/3rdparty/qcustomplot/qcustomplot.h \
    $$PWD/mainwindow.h \
    $$PWD/adbviewer.h \
    $$PWD/qplaintexteditcursor.h \
    $$PWD/chartmanager.h \
    $$PWD/chartrealtime.h \
    $$PWD/maincontainer.h \
    $$PWD/maincontainerform.h \
    $$PWD/adbexecute.h \
    $$PWD/settingswindow.h \
    $$PWD/src/ui/logcat/logcatview.h \
    $$PWD/src/ui/processes/processlistview.h \
    $$PWD/src/ui/monitors/topmonitorview.h \
    $$PWD/src/ui/monitors/dumpsysmonitorview.h

FORMS    += $$PWD/mainwindow.ui \
    $$PWD/settingswindow.ui


RESOURCES += \
    $$PWD/resources.qrc
