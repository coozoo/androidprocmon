/* Author: Yuriy Kuzin
 * The program's logging categories, all through the message handler in main.cpp.
 * - info: what is sent to the device (adb commands) and what it is; on by default, release too.
 *   Off with QT_LOGGING_RULES="apm.*.info=false" (one category: "apm.adb.info=false").
 * - debug: every round's output and rows; debug builds only (QT_NO_DEBUG_OUTPUT in release).
 * - warning: what failed.
 */
#ifndef APMLOG_H
#define APMLOG_H

#include <QLoggingCategory>

//the program starting: version, translation, settings
Q_DECLARE_LOGGING_CATEGORY(lcApp)
//adb, the commands sent to the device and what it says about itself
Q_DECLARE_LOGGING_CATEGORY(lcAdb)
//the monitors (top, dumpsys...) reading the device's output
Q_DECLARE_LOGGING_CATEGORY(lcMonitor)
//the charts and their rules
Q_DECLARE_LOGGING_CATEGORY(lcChart)
//files written on the computer (csv logs)
Q_DECLARE_LOGGING_CATEGORY(lcStorage)
//the windows
Q_DECLARE_LOGGING_CATEGORY(lcUi)

#endif // APMLOG_H
