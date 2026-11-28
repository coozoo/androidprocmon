# UI-free core: parsers and data handling, shared by the app and tests
INCLUDEPATH += $$PWD/legacy

CORE_HEADERS = \
    $$PWD/legacy/legacyparsers.h \
    $$PWD/legacy/legacychartrules.h

CORE_SOURCES = \
    $$PWD/legacy/legacyparsers.cpp \
    $$PWD/legacy/legacychartrules.cpp

HEADERS += $$CORE_HEADERS
SOURCES += $$CORE_SOURCES
