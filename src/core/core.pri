# UI-free core: parsers and data handling, shared by the app and tests
QT += network
INCLUDEPATH += $$PWD/parsers $$PWD/adb $$PWD/storage $$PWD/monitor $$PWD/update

CORE_HEADERS = \
    $$PWD/parsers/parsers.h \
    $$PWD/parsers/chartrules.h \
    $$PWD/parsers/timestamp.h \
    $$PWD/parsers/logcatentry.h \
    $$PWD/parsers/systeminfo.h \
    $$PWD/parsers/filesystem.h \
    $$PWD/parsers/remotefiles.h \
    $$PWD/adb/adbclient.h \
    $$PWD/adb/adberror.h \
    $$PWD/adb/devicewatcher.h \
    $$PWD/adb/wifidebug.h \
    $$PWD/adb/consolesession.h \
    $$PWD/adb/shellquote.h \
    $$PWD/adb/adbstream.h \
    $$PWD/adb/platformtools.h \
    $$PWD/adb/apmlog.h \
    $$PWD/storage/ziparchive.h \
    $$PWD/storage/apppaths.h \
    $$PWD/storage/chartrulesfile.h \
    $$PWD/storage/textfile.h \
    $$PWD/storage/statscsv.h \
    $$PWD/adb/devicesession.h \
    $$PWD/monitor/processlist.h \
    $$PWD/monitor/processsortfilter.h \
    $$PWD/monitor/topmonitor.h \
    $$PWD/monitor/dumpsysmonitor.h \
    $$PWD/monitor/cpustats.h \
    $$PWD/monitor/cpumonitor.h \
    $$PWD/monitor/threadmonitor.h \
    $$PWD/monitor/processactions.h \
    $$PWD/monitor/appactions.h \
    $$PWD/monitor/rowcap.h \
    $$PWD/monitor/diskiomonitor.h \
    $$PWD/monitor/fileactivitymonitor.h \
    $$PWD/monitor/filetransfer.h \
    $$PWD/monitor/screencapture.h \
    $$PWD/update/releasecheck.h

CORE_SOURCES = \
    $$PWD/parsers/parsers.cpp \
    $$PWD/parsers/chartrules.cpp \
    $$PWD/parsers/logcatentry.cpp \
    $$PWD/parsers/systeminfo.cpp \
    $$PWD/parsers/filesystem.cpp \
    $$PWD/parsers/remotefiles.cpp \
    $$PWD/adb/adbclient.cpp \
    $$PWD/adb/adberror.cpp \
    $$PWD/adb/devicewatcher.cpp \
    $$PWD/adb/wifidebug.cpp \
    $$PWD/adb/consolesession.cpp \
    $$PWD/adb/adbstream.cpp \
    $$PWD/adb/platformtools.cpp \
    $$PWD/adb/apmlog.cpp \
    $$PWD/storage/ziparchive.cpp \
    $$PWD/storage/apppaths.cpp \
    $$PWD/storage/chartrulesfile.cpp \
    $$PWD/storage/textfile.cpp \
    $$PWD/storage/statscsv.cpp \
    $$PWD/monitor/processlist.cpp \
    $$PWD/monitor/processsortfilter.cpp \
    $$PWD/monitor/topmonitor.cpp \
    $$PWD/monitor/dumpsysmonitor.cpp \
    $$PWD/monitor/cpustats.cpp \
    $$PWD/monitor/cpumonitor.cpp \
    $$PWD/monitor/threadmonitor.cpp \
    $$PWD/monitor/processactions.cpp \
    $$PWD/monitor/appactions.cpp \
    $$PWD/monitor/diskiomonitor.cpp \
    $$PWD/monitor/fileactivitymonitor.cpp \
    $$PWD/monitor/filetransfer.cpp \
    $$PWD/monitor/screencapture.cpp \
    $$PWD/update/releasecheck.cpp

# a project that links the core built as libapmcore (CONFIG += apmcore_linked: the UI test) takes
# only the include paths, not the sources again
!apmcore_linked {
    HEADERS += $$CORE_HEADERS
    SOURCES += $$CORE_SOURCES
}

# zip files are unpacked with zlib (Qt keeps its zip reader private)
LIBS += -lz
