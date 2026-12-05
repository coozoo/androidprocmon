/* Author: Yuriy Kuzin
 */
#include "logcatentry.h"

#include <QRegularExpression>

namespace Logcat {

Entry parse(const QString &line)
{
    //threadtime: date time pid tid level tag: message (the tag can be padded with spaces before ':')
    static const QRegularExpression threadtime(
        "^\\s*(\\d\\d-\\d\\d\\s+\\d\\d:\\d\\d:\\d\\d\\.\\d+)\\s+(\\d+)\\s+(\\d+)\\s+([VDIWEFA])\\s+(.*?)\\s*: (.*)$");
    //brief: level/tag( pid): message
    static const QRegularExpression brief("^\\s*([VDIWEFA])/(.*?)\\(\\s*(\\d+)\\): (.*)$");
    Entry entry;
    QString text = line;
    if (text.endsWith('\n'))
        {
            text.chop(1);
        }
    if (text.endsWith('\r'))
        {
            text.chop(1);
        }
    QRegularExpressionMatch match = threadtime.match(text);
    if (match.hasMatch())
        {
            entry.valid = true;
            entry.time = match.captured(1);
            entry.pid = match.captured(2).toInt();
            entry.tid = match.captured(3).toInt();
            entry.level = match.captured(4).at(0);
            entry.levelStart = match.capturedStart(4);
            entry.tag = match.captured(5);
            entry.message = match.captured(6);
            return entry;
        }
    match = brief.match(text);
    if (match.hasMatch())
        {
            entry.valid = true;
            entry.level = match.captured(1).at(0);
            entry.levelStart = match.capturedStart(1);
            entry.tag = match.captured(2).trimmed();
            entry.pid = match.captured(3).toInt();
            entry.message = match.captured(4);
        }
    return entry;
}

namespace {
//parse()'s regular expressions: \s and \d are the ASCII ones
bool isSpace(char16_t c)
{
    return c == ' ' || c == '\t';
}

bool isDigit(char16_t c)
{
    return c >= '0' && c <= '9';
}

bool isLevel(char16_t c)
{
    return c == 'V' || c == 'D' || c == 'I' || c == 'W' || c == 'E' || c == 'F' || c == 'A';
}

//from at: digits, how many (at least min); -1 when fewer
qsizetype digits(const QString &text, qsizetype at, qsizetype min = 1)
{
    qsizetype end = at;
    while (end < text.size() && isDigit(text.at(end).unicode()))
        {
            end++;
        }
    return end - at >= min ? end : -1;
}

//from at: spaces (at least one); -1 when none
qsizetype spaces(const QString &text, qsizetype at)
{
    qsizetype end = at;
    while (end < text.size() && isSpace(text.at(end).unicode()))
        {
            end++;
        }
    return end > at ? end : -1;
}

//at is a character c
bool is(const QString &text, qsizetype at, char c)
{
    return at >= 0 && at < text.size() && text.at(at) == QLatin1Char(c);
}

//threadtime: "11-29 05:20:01.123  1234  1240 E Tag  : message"
bool scanThreadtime(const QString &text, qsizetype at, Entry &entry)
{
    //date and time: \d\d-\d\d\s+\d\d:\d\d:\d\d\.\d+
    if (digits(text, at, 2) != at + 2 || !is(text, at + 2, '-') || digits(text, at + 3, 2) != at + 5)
        {
            return false;
        }
    at = spaces(text, at + 5);
    for (int part = 0; part < 3 && at >= 0; part++)
        {
            if (digits(text, at, 2) != at + 2 || !is(text, at + 2, part < 2 ? ':' : '.'))
                {
                    return false;
                }
            at += 3;
        }
    if (at < 0 || (at = digits(text, at)) < 0)
        {
            return false;
        }
    //pid, tid
    for (int part = 0; part < 2; part++)
        {
            if ((at = spaces(text, at)) < 0 || (at = digits(text, at)) < 0)
                {
                    return false;
                }
        }
    if ((at = spaces(text, at)) < 0 || at >= text.size() || !isLevel(text.at(at).unicode()))
        {
            return false;
        }
    const qsizetype level = at;
    if ((at = spaces(text, at + 1)) < 0)
        {
            return false;
        }
    //the tag ends where the first ": " is, without the spaces before it
    const qsizetype colon = text.indexOf(QLatin1String(": "), at);
    if (colon < 0)
        {
            return false;
        }
    qsizetype tagEnd = colon;
    while (tagEnd > at && isSpace(text.at(tagEnd - 1).unicode()))
        {
            tagEnd--;
        }
    entry.valid = true;
    entry.level = text.at(level);
    entry.levelStart = int(level);
    entry.tag = text.mid(at, tagEnd - at);
    entry.message = text.mid(colon + 2);
    return true;
}

//brief: "E/Tag( 1234): message"
bool scanBrief(const QString &text, qsizetype at, Entry &entry)
{
    if (at >= text.size() || !isLevel(text.at(at).unicode()) || !is(text, at + 1, '/'))
        {
            return false;
        }
    const qsizetype level = at;
    const qsizetype tag = at + 2;
    //the tag ends at the first "(" followed by spaces, digits and "): "
    for (qsizetype open = text.indexOf(QLatin1Char('('), tag); open >= 0; open = text.indexOf(QLatin1Char('('), open + 1))
        {
            qsizetype end = open + 1;
            while (end < text.size() && isSpace(text.at(end).unicode()))
                {
                    end++;
                }
            end = digits(text, end);
            if (end >= 0 && is(text, end, ')') && is(text, end + 1, ':') && is(text, end + 2, ' '))
                {
                    entry.valid = true;
                    entry.level = text.at(level);
                    entry.levelStart = int(level);
                    entry.tag = text.mid(tag, open - tag).trimmed();
                    entry.message = text.mid(end + 3);
                    return true;
                }
        }
    return false;
}
}

Entry scan(const QString &line)
{
    //line ends and other separators: what parse()'s "." and "$" do with them is left to parse()
    for (const QChar c : line)
        {
            const char16_t u = c.unicode();
            if ((u < 0x20 && u != '\t') || u == 0x85 || u == 0x2028 || u == 0x2029)
                {
                    return parse(line);
                }
        }
    Entry entry;
    qsizetype at = 0;
    while (at < line.size() && isSpace(line.at(at).unicode()))
        {
            at++;
        }
    if (!scanThreadtime(line, at, entry))
        {
            entry = Entry();
            scanBrief(line, at, entry);
        }
    return entry;
}

int levelRank(QChar level)
{
    switch (level.unicode())
        {
        case 'V': return 0;
        case 'D': return 1;
        case 'I': return 2;
        case 'W': return 3;
        case 'E': return 4;
        case 'F':
        case 'A': return 5;
        default: return -1;
        }
}

bool Filter::matches(const Entry &entry) const
{
    if (!entry.valid)
        {
            return tags.isEmpty() && pids.isEmpty() && package.isEmpty();
        }
    if (levelRank(entry.level) < levelRank(minLevel))
        {
            return false;
        }
    if (!pids.isEmpty() && !pids.contains(entry.pid)
        && (package.isEmpty() || appEvent(entry, package).kind == AppEvent::Kind::None))
        {
            return false;
        }
    if (!tags.isEmpty())
        {
            for (const QString &tag : tags)
                {
                    if (entry.tag.contains(tag, Qt::CaseInsensitive))
                        {
                            return true;
                        }
                }
            return false;
        }
    return true;
}

namespace {
bool isOf(const QString &process, const QString &package)
{
    return process == package || (process.startsWith(package) && process.at(package.size()) == QLatin1Char(':'));
}
}

AppEvent appEvent(const Entry &entry, const QString &package)
{
    AppEvent event;
    if (!entry.valid || package.isEmpty() || !entry.message.contains(package))
        {
            return event;
        }
    const auto found = [&](AppEvent::Kind kind, const QRegularExpressionMatch &match, int pidGroup, int nameGroup)
    {
        if (match.hasMatch() && isOf(match.captured(nameGroup), package))
            {
                event.kind = kind;
                event.pid = pidGroup > 0 ? match.captured(pidGroup).toInt() : -1;
                return true;
            }
        return false;
    };
    if (entry.tag == QLatin1String("ActivityManager"))
        {
            //"Start proc 4321:com.example.app/u0a77 for activity ...", before Android 7: "Start proc com.example.app for activity ...: pid=4321 uid=..."
            static const QRegularExpression started("^Start proc (\\d+):([^/\\s]+)/");
            static const QRegularExpression startedOld("^Start proc ([^\\s]+) for .*\\bpid=(\\d+)");
            //"Process com.example.app (pid 4321) has died", "Killing 4321:com.example.app/u0a77 (adj 906): empty"
            static const QRegularExpression died("^Process ([^\\s]+) \\(pid (\\d+)\\) has died");
            static const QRegularExpression killed("^Killing (\\d+):([^/\\s]+)/");
            //"ANR in com.example.app (com.example.app/.Main)"
            static const QRegularExpression anr("^ANR in ([^\\s]+)");
            found(AppEvent::Kind::Started, started.match(entry.message), 1, 2)
                || found(AppEvent::Kind::Started, startedOld.match(entry.message), 2, 1)
                || found(AppEvent::Kind::Died, died.match(entry.message), 2, 1)
                || found(AppEvent::Kind::Died, killed.match(entry.message), 1, 2)
                || found(AppEvent::Kind::NotResponding, anr.match(entry.message), 0, 1);
        }
    else if (entry.tag == QLatin1String("AndroidRuntime"))
        {
            //after "FATAL EXCEPTION: main": "Process: com.example.app, PID: 4321"
            static const QRegularExpression crashed("^Process: ([^,\\s]+), PID: (\\d+)");
            found(AppEvent::Kind::Crashed, crashed.match(entry.message), 2, 1);
        }
    else if (entry.tag == QLatin1String("DEBUG"))
        {
            //a native crash: "pid: 4321, tid: 4400, name: RenderThread  >>> com.example.app <<<"
            static const QRegularExpression native("^pid: (\\d+), tid: \\d+, name: .*>>> ([^\\s]+) <<<");
            found(AppEvent::Kind::Crashed, native.match(entry.message), 1, 2);
        }
    return event;
}

bool isCrash(const Entry &entry)
{
    if (!entry.valid)
        {
            return false;
        }
    const int rank = levelRank(entry.level);
    return rank == 5 || (rank == 4 && entry.tag == QLatin1String("AndroidRuntime"))
           || (rank == 4 && entry.tag == QLatin1String("ActivityManager") && entry.message.startsWith(QLatin1String("ANR in ")));
}

QStringList Filter::splitTags(const QString &text)
{
    QStringList tags;
    for (const QString &part : text.split(',', Qt::SkipEmptyParts))
        {
            const QString tag = part.trimmed();
            if (!tag.isEmpty())
                {
                    tags << tag;
                }
        }
    return tags;
}

QSet<int> parsePids(const QString &output, const QString &package)
{
    QSet<int> pids;
    const QString trimmed = output.trimmed();
    //pidof: "4321 4400"
    static const QRegularExpression numbers("^\\d+(\\s+\\d+)*$");
    if (numbers.match(trimmed).hasMatch())
        {
            static const QRegularExpression spaces("\\s+");
            for (const QString &pid : trimmed.split(spaces, Qt::SkipEmptyParts))
                {
                    pids.insert(pid.toInt());
                }
            return pids;
        }
    //ps: "u0_a77  4321  612 1556480 ... com.example.app"
    for (const QString &line : output.split('\n'))
        {
            const QStringList columns = line.simplified().split(' ', Qt::SkipEmptyParts);
            if (columns.size() < 3)
                {
                    continue;
                }
            const QString name = columns.last();
            if (name == package || name.startsWith(package + ":"))
                {
                    bool ok = false;
                    const int pid = columns[1].toInt(&ok);
                    if (ok)
                        {
                            pids.insert(pid);
                        }
                }
        }
    return pids;
}

bool parseSavedFilter(const QString &line, QString &text, bool &regexp)
{
    QString l = line;
    while (l.endsWith(QLatin1Char('\r')) || l.endsWith(QLatin1Char('\n')))
        l.chop(1);
    const qsizetype comma = l.lastIndexOf(QLatin1Char(','));
    const QString flag = comma < 0 ? QString() : l.mid(comma + 1);
    const bool hasFlag = flag == QLatin1String("true") || flag == QLatin1String("false");
    text = hasFlag ? l.left(comma) : l;
    regexp = flag == QLatin1String("true");
    return !text.trimmed().isEmpty();
}

} // namespace Logcat
