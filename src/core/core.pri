# UI-free core: parsers and data handling, shared by the app and tests
INCLUDEPATH += $$PWD/parsers

CORE_HEADERS = \
    $$PWD/parsers/parsers.h \
    $$PWD/parsers/chartrules.h

CORE_SOURCES = \
    $$PWD/parsers/parsers.cpp \
    $$PWD/parsers/chartrules.cpp

HEADERS += $$CORE_HEADERS
SOURCES += $$CORE_SOURCES
