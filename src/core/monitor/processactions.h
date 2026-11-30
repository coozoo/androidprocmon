/* Author: Yuriy Kuzin
 * What the process list's menu does to a process (signals, priority, force-stop of an app):
 * the shell commands, run as root when asked, and what their output means.
 */
#ifndef PROCESSACTIONS_H
#define PROCESSACTIONS_H

#include <QString>

namespace ProcessActions {

enum class Signal { Terminate, Kill, Stop, Continue };

struct Outcome
{
    bool ok = false;
    //a process of another user (an app, a system one) without root
    bool needsRoot = false;
    //su is not on the device
    bool noRoot = false;
    //the process ended meanwhile
    bool gone = false;
    //the device's own words when it failed
    QString message;
};

//"TERM", "KILL", "STOP", "CONT"
QString signalName(Signal signal);
QString signalCommand(qint64 pid, Signal signal);
//the nice value set as given (-20 highest .. 19 lowest; renice only adds, so the step is from the current value)
QString niceCommand(qint64 pid, int nice);
QString forceStopCommand(const QString &package);
//the command as root: "su -c" (Magisk, SuperSU), "su 0" on builds whose su has no -c
QString asRoot(const QString &command);
//the command, and the line telling its exit code (adb shell doesn't pass it on old Androids)
QString withExitCode(const QString &command);
Outcome interpret(const QString &output);
//the package of an app process ("com.example.app:remote" -> "com.example.app"); empty for others
QString packageOf(const QString &processName);
//the package whose private folder this is (/data/data/<package>/..., /data/user/0/<package>/...); empty for others
QString packageOfFolder(const QString &folder);
//The command as the app's own user (run-as), where the app is debuggable: without root that is the only way
//into another app's files and /proc/PID/fd. As the shell elsewhere. Runs as the app: runAsMarker() is the first line.
QString asAppOrShell(const QString &package, const QString &command);
QString runAsMarker();

} // namespace ProcessActions

#endif // PROCESSACTIONS_H
