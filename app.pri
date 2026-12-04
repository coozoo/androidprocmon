# Everything of the program but main.cpp: shared by androidprocmon.pro and the UI tests

INCLUDEPATH += \
    $$PWD/3rdparty/qcustomplot \
    $$PWD/src/ui \
    $$PWD/src/ui/console \
    $$PWD/src/ui/charts \
    $$PWD/src/ui/logcat \
    $$PWD/src/ui/processes \
    $$PWD/src/ui/monitors

include($$PWD/src/core/core.pri)

SOURCES += \
    $$PWD/3rdparty/qcustomplot/qcustomplot.cpp \
    $$PWD/src/ui/mainwindow.cpp \
    $$PWD/src/ui/maincontainer.cpp \
    $$PWD/src/ui/settingswindow.cpp \
    $$PWD/src/ui/adbviewer.cpp \
    $$PWD/src/ui/console/adbexecute.cpp \
    $$PWD/src/ui/console/consoletab.cpp \
    $$PWD/src/ui/console/qplaintexteditcursor.cpp \
    $$PWD/src/ui/charts/chartmanager.cpp \
    $$PWD/src/ui/charts/chartrealtime.cpp \
    $$PWD/src/ui/logcat/logcatview.cpp \
    $$PWD/src/ui/logcat/logcathighlighter.cpp \
    $$PWD/src/ui/processes/processlistview.cpp \
    $$PWD/src/ui/monitors/topmonitorview.cpp \
    $$PWD/src/ui/monitors/dumpsysmonitorview.cpp \
    $$PWD/src/ui/monitors/cpumonitorview.cpp \
    $$PWD/src/ui/systeminfoview.cpp \
    $$PWD/src/ui/filesview.cpp \
    $$PWD/src/ui/filebrowserview.cpp \
    $$PWD/src/ui/screencaptureview.cpp \
    $$PWD/src/ui/processes/threadsdialog.cpp \
    $$PWD/src/ui/updater.cpp \
    $$PWD/src/ui/download.cpp \
    $$PWD/src/ui/platformtoolsdialog.cpp \
    $$PWD/src/ui/wifidialog.cpp \
    $$PWD/src/ui/savedtoast.cpp

HEADERS += \
    $$PWD/3rdparty/qcustomplot/qcustomplot.h \
    $$PWD/src/ui/mainwindow.h \
    $$PWD/src/ui/maincontainer.h \
    $$PWD/src/ui/maincontainerform.h \
    $$PWD/src/ui/settingswindow.h \
    $$PWD/src/ui/adbviewer.h \
    $$PWD/src/ui/console/adbexecute.h \
    $$PWD/src/ui/console/consoletab.h \
    $$PWD/src/ui/console/qplaintexteditcursor.h \
    $$PWD/src/ui/charts/chartmanager.h \
    $$PWD/src/ui/charts/chartrealtime.h \
    $$PWD/src/ui/logcat/logcatview.h \
    $$PWD/src/ui/logcat/logcathighlighter.h \
    $$PWD/src/ui/processes/processlistview.h \
    $$PWD/src/ui/monitors/topmonitorview.h \
    $$PWD/src/ui/monitors/dumpsysmonitorview.h \
    $$PWD/src/ui/monitors/cpumonitorview.h \
    $$PWD/src/ui/systeminfoview.h \
    $$PWD/src/ui/filesview.h \
    $$PWD/src/ui/filebrowserview.h \
    $$PWD/src/ui/screencaptureview.h \
    $$PWD/src/ui/loadbardelegate.h \
    $$PWD/src/ui/tablefit.h \
    $$PWD/src/ui/processes/threadsdialog.h \
    $$PWD/src/ui/updater.h \
    $$PWD/src/ui/download.h \
    $$PWD/src/ui/platformtoolsdialog.h \
    $$PWD/src/ui/wifidialog.h \
    $$PWD/src/ui/savedtoast.h

FORMS += \
    $$PWD/src/ui/mainwindow.ui \
    $$PWD/src/ui/settingswindow.ui

RESOURCES += \
    $$PWD/resources.qrc
