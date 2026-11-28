# UI-free core: parsers and data handling, shared by the app and tests
INCLUDEPATH += $$PWD/parsers $$PWD/adb $$PWD/storage

CORE_HEADERS = \
    $$PWD/parsers/parsers.h \
    $$PWD/parsers/chartrules.h \
    $$PWD/adb/adbclient.h \
    $$PWD/storage/apppaths.h \
    $$PWD/storage/textfile.h

CORE_SOURCES = \
    $$PWD/parsers/parsers.cpp \
    $$PWD/parsers/chartrules.cpp \
    $$PWD/adb/adbclient.cpp \
    $$PWD/storage/apppaths.cpp \
    $$PWD/storage/textfile.cpp

HEADERS += $$CORE_HEADERS
SOURCES += $$CORE_SOURCES
