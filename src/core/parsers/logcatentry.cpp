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
            return tags.isEmpty() && pids.isEmpty();
        }
    if (levelRank(entry.level) < levelRank(minLevel))
        {
            return false;
        }
    if (!pids.isEmpty() && !pids.contains(entry.pid))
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
            for (const QString &pid : trimmed.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts))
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

} // namespace Logcat
