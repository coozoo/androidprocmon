#-------------------------------------------------
#
# Project created by QtCreator 2016-10-07T10:31:44
#
#-------------------------------------------------

QT       += core gui printsupport network

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = androidprocmon

TRANSLATIONS = ./translations/$${TARGET}_en_US.ts ./translations/$${TARGET}_uk_UA.ts
CODECFORSRC = UTF-8
TEMPLATE = app

CONFIG += c++20
CONFIG += lrelease
CONFIG += embed_translations
# do not show qDebug() messages in release builds
CONFIG(release, debug|release):DEFINES += QT_NO_DEBUG_OUTPUT

include(app.pri)

SOURCES += main.cpp

# A build for a release knows which it is (CI sets it), so it can tell when there is a newer one
RELEASE_TAG = $$(APM_RELEASE_TAG)
!isEmpty(RELEASE_TAG): DEFINES += APM_RELEASE_TAG=\\\"$$RELEASE_TAG\\\"

win32:RC_FILE = myapp.rc
macx:ICON = computer.icns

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
    TEST_NAMES = adbdevices topdetect topproclist topmonitor dumpsys logcat statcsv chartrules apppaths textfile releasecheck platformtools processsort processstream wifidebug console cpu sysinfo files
    unix:!macx: TEST_NAMES += ui
    check.commands = \
        mkdir -p $$OUT_PWD/tests-shadow && \
        cd $$OUT_PWD/tests-shadow && \
        $(QMAKE) $$PWD/tests/tests.pro && \
        $(MAKE)
    for(t, TEST_NAMES): check.commands += && QT_QPA_PLATFORM=offscreen ./$${t}/tst_$${t}

    QMAKE_EXTRA_TARGETS += check
}
