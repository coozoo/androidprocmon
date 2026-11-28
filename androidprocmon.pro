#-------------------------------------------------
#
# Project created by QtCreator 2016-10-07T10:31:44
#
#-------------------------------------------------

QT       += core gui charts printsupport

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets printsupport

TARGET = androidprocmon

TRANSLATIONS = ./translations/$${TARGET}_en_US.ts ./translations/$${TARGET}_uk_UA.ts
CODECFORSRC = UTF-8
TEMPLATE = app

CONFIG += c++17
CONFIG += lrelease

INCLUDEPATH += $$PWD/3rdparty/qcustomplot

include(src/core/core.pri)

SOURCES += \
    3rdparty/qcustomplot/qcustomplot.cpp \
    main.cpp\
    mainwindow.cpp \
    adbviewer.cpp \
    qplaintexteditcursor.cpp \
    chartmanager.cpp \
    chartrealtime.cpp \
    maincontainer.cpp \
    adbexecute.cpp \
    settingswindow.cpp

HEADERS  += \
    3rdparty/qcustomplot/qcustomplot.h \
    mainwindow.h \
    adbviewer.h \
    qplaintexteditcursor.h \
    chartmanager.h \
    chartrealtime.h \
    maincontainer.h \
    maincontainerform.h \
    adbexecute.h \
    settingswindow.h

FORMS    += mainwindow.ui \
    settingswindow.ui


win32:RC_FILE = myapp.rc
macx:RC_FILE = computer.icns

RESOURCES += \
    resources.qrc

DISTFILES +=

binary.files += $$TARGET
binary.path = /usr/bin
translations.files += ./translations/$$files(*.qm/*.qm,true)
translations.path = /usr/share/$$TARGET
icon.files += images/computer.png
icon.path += /usr/share/icons/hicolor/scalable/apps
desktop.files += $${TARGET}.desktop
desktop.path += /usr/share/applications/
INSTALLS += binary translations icon desktop

# Tests are opt-in: pass `CONFIG+=tests` to qmake to add the `check`
# target. Release builds (build_all.yml) never set it.
#
# Tests build into a shadow subdir under the current Makefile dir
# ($$OUT_PWD). Source path comes from $$PWD.
tests {
    TEST_NAMES = adbdevices topdetect topproclist topmonitor dumpsys logcat statcsv chartrules
    check.commands = \
        mkdir -p $$OUT_PWD/tests-shadow && \
        cd $$OUT_PWD/tests-shadow && \
        $(QMAKE) $$PWD/tests/tests.pro && \
        $(MAKE)
    for(t, TEST_NAMES): check.commands += && QT_QPA_PLATFORM=offscreen ./$${t}/tst_$${t}

    QMAKE_EXTRA_TARGETS += check
}
