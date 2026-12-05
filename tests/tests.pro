# Aggregator for the test binaries.
# The core is built once (apmcore), each test links it: the tests wait only for it and are
# built side by side (make -j).

TEMPLATE = subdirs

TESTS = \
    adbdevices \
    topdetect \
    topproclist \
    topmonitor \
    dumpsys \
    logcat \
    statcsv \
    chartrules \
    apppaths \
    textfile \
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
unix:!macx: TESTS += ui

SUBDIRS = apmcore $$TESTS
for(t, TESTS): $${t}.depends = apmcore
