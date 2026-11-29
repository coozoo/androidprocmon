# The core as a static library, built once and linked by every test

TEMPLATE = lib
CONFIG += staticlib c++20
QT += core gui network
TARGET = apmcore

include(../../src/core/core.pri)
