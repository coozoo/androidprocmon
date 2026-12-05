/* Author: Yuriy Kuzin
 */
#include "processactions.h"
#include "shellquote.h"

#include <QRegularExpression>
#include <QStringList>

namespace ProcessActions {

namespace {
const char kExitMarker[] = "__APM_RC__";
const char kRunAsMarker[] = "__APM_RUNAS__";
}

QString signalName(Signal signal)
{
    switch (signal)
        {
        case Signal::Terminate:
            return "TERM";
        case Signal::Kill:
            return "KILL";
        case Signal::Stop:
            return "STOP";
        case Signal::Continue:
            return "CONT";
        }
    return "TERM";
}

QString signalCommand(qint64 pid, Signal signal)
{
    return QString("kill -%1 %2").arg(signalName(signal)).arg(pid);
}

QString niceCommand(qint64 pid, int nice)
{
    //the nice value is field 19 of /proc/PID/stat, the 17th after the name (which can hold spaces)
    return QString("renice -n $(( %1 - $(sed \"s/.*) //\" /proc/%2/stat | cut -d\" \" -f17) )) -p %2").arg(qBound(-20, nice, 19)).arg(pid);
}

QString forceStopCommand(const QString &package)
{
    return "am force-stop " + package;
}

QString asRoot(const QString &command)
{
    //into su's single quotes: a ' of the command (a folder's or a process's name) must not end them
    const QString quoted = Shell::quote(command);
    return QString("if su -c true >/dev/null 2>&1; then su -c %1; else su 0 sh -c %1; fi").arg(quoted);
}

QString withExitCode(const QString &command)
{
    return command + "; echo \"" + kExitMarker + " $?\"";
}

Outcome interpret(const QString &output)
{
    Outcome outcome;
    static const QRegularExpression marker(QString(kExitMarker) + " (\\d+)");
    const QRegularExpressionMatch match = marker.match(output);
    const int exitCode = match.hasMatch() ? match.captured(1).toInt() : -1;
    QStringList said;
    for (const QString &line : output.split('\n'))
        {
            const QString text = line.trimmed();
            if (!text.isEmpty() && !text.startsWith(kExitMarker))
                {
                    said << text;
                }
        }
    outcome.message = said.join('\n');
    const QString lower = outcome.message.toLower();
    outcome.noRoot = lower.contains("su: not found") || lower.contains("su: inaccessible or not found")
                     || (lower.contains("su:") && lower.contains("not found")) || exitCode == 127;
    outcome.needsRoot = !outcome.noRoot && (lower.contains("operation not permitted") || lower.contains("permission denied"));
    outcome.gone = lower.contains("no such process") || lower.contains("no such file");
    //am force-stop says nothing and returns 0 even for a package that isn't there
    outcome.ok = exitCode == 0 && !outcome.noRoot && !outcome.needsRoot && !outcome.gone && !lower.contains("error");
    return outcome;
}

QString packageOf(const QString &processName)
{
    const QString name = processName.section(':', 0, 0).trimmed();
    //java packages: two or more dot separated parts, no paths, no kernel threads in brackets
    static const QRegularExpression package("^[A-Za-z][A-Za-z0-9_]*(\\.[A-Za-z0-9_]+)+$");
    return package.match(name).hasMatch() ? name : QString();
}

QString packageOfFolder(const QString &folder)
{
    static const QRegularExpression privateFolder("^/data/(?:data|user/\\d+|user_de/\\d+)/([^/]+)(?:/|$)");
    const QRegularExpressionMatch match = privateFolder.match(folder.trimmed());
    return match.hasMatch() ? packageOf(match.captured(1)) : QString();
}

QString asAppOrShell(const QString &package, const QString &command)
{
    //run-as answers "package not debuggable" (or is not there) for the others
    const QString app = Shell::quote(package);
    return QString("if run-as %1 true >/dev/null 2>&1; then echo %2; exec run-as %1 sh -c %3; else %4; fi")
        .arg(app, kRunAsMarker, Shell::quote(command), command);
}

QString runAsMarker()
{
    return kRunAsMarker;
}

} // namespace ProcessActions
