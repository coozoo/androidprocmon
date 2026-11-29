# Aggregator for the test binaries.
# The core is built once (apmcore), each test links it.

TEMPLATE = subdirs
CONFIG  += ordered

SUBDIRS = \
    apmcore \
    adbdevices \
    topdetect \
    topproclist \
    topmonitor \
    dumpsys \
    logcat \
    statcsv \
    chartrules \
    apppaths \
    releasecheck \
    platformtools \
    processsort \
    processstream \
    wifidebug \
    console \
    cpu \
    sysinfo \
    files

# the fake adb is a Python script with a shebang
unix:!macx: SUBDIRS += ui
