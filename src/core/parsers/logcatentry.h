/* Author: Yuriy Kuzin
 * One logcat line in its fields, and which lines the logcat view shows.
 */
#ifndef LOGCATENTRY_H
#define LOGCATENTRY_H

#include <QChar>
#include <QSet>
#include <QString>
#include <QStringList>

namespace Logcat {

// "11-29 05:20:01.123  1234  1240 E AndroidRuntime: FATAL EXCEPTION: main" (logcat -v threadtime),
// or the older default "E/AndroidRuntime( 1234): FATAL EXCEPTION: main" (brief)
struct Entry
{
    bool valid = false;  // false: a line of logcat's own ("--------- beginning of main") or not a log line
    QString time;        // "11-29 05:20:01.123" (threadtime only)
    int pid = -1;
    int tid = -1;
    QChar level;         // V D I W E F (A, assert, counts as F)
    QString tag;
    QString message;
    int levelStart = -1; // where the level letter is in the line (for colouring), -1 when none
};

Entry parse(const QString &line);

// The same line as parse() reads it, but only what colours it: valid, level, levelStart, tag and
// message (time, pid and tid stay unset). No regular expressions: the view's highlighter runs it
// for every line it draws.
Entry scan(const QString &line);

// V 0, D 1, I 2, W 3, E 4, F/A 5; -1 for anything else
int levelRank(QChar level);

// What a line of the system says about an app's process (package, or one of its processes
// "package:remote"): started, died or killed, crashed (Java or native), not responding
struct AppEvent
{
    enum class Kind {
        None,
        Started,
        Died,
        Crashed,
        NotResponding,
    };
    Kind kind = Kind::None;
    int pid = -1;        // -1 when the line has none (ANR in ...)
};

AppEvent appEvent(const Entry &entry, const QString &package);

// A line of a crash: what ended an app (AndroidRuntime's errors), a fatal line (a native crash,
// an abort), an app not responding
bool isCrash(const Entry &entry);

// What the view shows: lines from minLevel up, of these tags and processes. A line logcat writes
// itself (not a log line) is kept unless tags or processes are asked for.
struct Filter
{
    QChar minLevel = QLatin1Char('V');
    QStringList tags;    // any of them, part of the tag, case-insensitive; empty: all
    QSet<int> pids;      // empty: all
    QString package;     // with pids: also the system's lines about this app (started, died, crashed)

    bool isEmpty() const { return levelRank(minLevel) <= 0 && tags.isEmpty() && pids.isEmpty() && package.isEmpty(); }
    bool matches(const Entry &entry) const;
    bool operator==(const Filter &other) const = default;
    // "ActivityManager, Gcm" -> tags
    static QStringList splitTags(const QString &text);
};

// The processes of an app from "pidof <package> || ps" output: pidof's numbers, or the PID column
// of ps lines whose name is the package or one of its processes ("com.example.app:remote").
// "1234" alone (a number typed) is that PID.
QSet<int> parsePids(const QString &output, const QString &package);

// One line of the saved filters file: "text,true" (the text is a regexp) or "text,false". The text
// may hold commas (a regexp's "\d{1,3}"), so the flag is after the last one; a line without a flag
// is plain text. False for an empty line, nothing to add then.
bool parseSavedFilter(const QString &line, QString &text, bool &regexp);

} // namespace Logcat

#endif // LOGCATENTRY_H
