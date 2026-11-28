/* topVersion strings as adbViewer stores them (output of the detection commands, simplified) */
#ifndef TOPVERSIONS_H
#define TOPVERSIONS_H

#include <QString>

namespace topversions {
// real: SM-G930F Android 8, toybox 0.7.3: the busybox probe error is stored, and as it contains
// "busybox" the busybox branch is used everywhere (topCommand " busybox top ")
const QString android8NoBusybox = "/system/bin/sh: busybox: not found";
const QString toybox073 = "toybox 0.7.3--android";
// synthetic
const QString toybox08 = "toybox 0.8.0-android";
const QString busybox = "BusyBox v1.29.3 (2018-11-24 22:10:24 CET) multi-call binary.";
const QString oldEmpty = "";
// old toolbox top rejects --version and prints usage (stderr is merged)
const QString oldInvalid = "Invalid argument \"--version\". Usage: top [ -m max_procs ] [ -n iterations ] [ -d delay ] [ -s sort_column ] [ -t ] [ -h ]";
}

#endif // TOPVERSIONS_H
