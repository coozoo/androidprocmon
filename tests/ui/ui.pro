# UI smoke test: the program's widgets against a fake adb (Linux: the fake is a Python script)

QT += core gui widgets printsupport testlib
CONFIG += console testcase c++20
CONFIG -= app_bundle
TARGET = tst_ui

include(../../app.pri)
INCLUDEPATH += $$PWD/../common

SOURCES += tst_ui.cpp

DEFINES += APM_TESTS_DIR=\\\"$$PWD/..\\\"

# Qt's own headers trip this warning of GCC 16; nothing of ours to fix
*-g++*: QMAKE_CXXFLAGS_WARN_ON += -Wno-sfinae-incomplete
