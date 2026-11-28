#-------------------------------------------------
#
# Project created by QtCreator 2016-10-07T10:31:44
#
#-------------------------------------------------

QT       += core gui printsupport

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = androidprocmon

TRANSLATIONS = ./translations/$${TARGET}_en_US.ts ./translations/$${TARGET}_uk_UA.ts
CODECFORSRC = UTF-8
TEMPLATE = app

CONFIG += c++17
CONFIG += lrelease
CONFIG += embed_translations
# do not show qDebug() messages in release builds
CONFIG(release, debug|release):DEFINES += QT_NO_DEBUG_OUTPUT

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
macx:ICON = computer.icns

RESOURCES += \
    resources.qrc

DISTFILES +=

# the built binary, wherever the build folder is (shadow builds too)
target.path = /usr/bin
# translations are embedded (embed_translations), nothing to install for them
# the icon gets the program's name, a generic "computer" clashes with icon themes
icon.path = /usr/share/icons/hicolor/256x256/apps
icon.extra = install -D -m 644 $$PWD/images/computer.png $(INSTALL_ROOT)/usr/share/icons/hicolor/256x256/apps/$${TARGET}.png
desktop.files += $${TARGET}.desktop
desktop.path += /usr/share/applications/
metainfo.files += io.github.coozoo.androidprocmon.metainfo.xml
metainfo.path = /usr/share/metainfo
INSTALLS += target icon desktop metainfo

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
