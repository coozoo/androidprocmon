# UI-free core: parsers and data handling, shared by the app and tests
INCLUDEPATH += $$PWD/parsers $$PWD/adb $$PWD/storage $$PWD/monitor

CORE_HEADERS = \
    $$PWD/parsers/parsers.h \
    $$PWD/parsers/chartrules.h \
    $$PWD/adb/adbclient.h \
    $$PWD/storage/apppaths.h \
    $$PWD/storage/textfile.h \
    $$PWD/storage/statscsv.h \
    $$PWD/adb/devicesession.h \
    $$PWD/monitor/processlist.h \
    $$PWD/monitor/topmonitor.h \
    $$PWD/monitor/dumpsysmonitor.h

CORE_SOURCES = \
    $$PWD/parsers/parsers.cpp \
    $$PWD/parsers/chartrules.cpp \
    $$PWD/adb/adbclient.cpp \
    $$PWD/storage/apppaths.cpp \
    $$PWD/storage/textfile.cpp \
    $$PWD/storage/statscsv.cpp \
    $$PWD/monitor/processlist.cpp \
    $$PWD/monitor/topmonitor.cpp \
    $$PWD/monitor/dumpsysmonitor.cpp

HEADERS += $$CORE_HEADERS
SOURCES += $$CORE_SOURCES
