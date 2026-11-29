# Included by every test .pro: the core's headers, the library built by
# apmcore/apmcore.pro (first in tests.pro) and the shared test helpers.

QT += core gui network testlib
QT -= widgets
CONFIG += console testcase c++20
CONFIG -= app_bundle

INCLUDEPATH += $$PWD/../src/core/parsers $$PWD/../src/core/adb $$PWD/../src/core/storage $$PWD/../src/core/monitor $$PWD/../src/core/update $$PWD/common

LIBS += -L$$OUT_PWD/../apmcore -lapmcore -lz
PRE_TARGETDEPS += $$OUT_PWD/../apmcore/libapmcore.a

# fixtures and golden files are read from the source tree
DEFINES += APM_TESTS_DIR=\\\"$$PWD\\\"

# Qt's own headers trip this warning of GCC 16; nothing of ours to fix
*-g++*: QMAKE_CXXFLAGS_WARN_ON += -Wno-sfinae-incomplete
