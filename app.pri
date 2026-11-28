# Everything of the program but main.cpp: shared by androidprocmon.pro and the UI tests

INCLUDEPATH += $$PWD/3rdparty/qcustomplot $$PWD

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
    $$PWD/settingswindow.cpp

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
    $$PWD/settingswindow.h

FORMS    += $$PWD/mainwindow.ui \
    $$PWD/settingswindow.ui


RESOURCES += \
    $$PWD/resources.qrc
