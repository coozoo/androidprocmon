/* Author: Yuriy Kuzin
 */
#include "filesystem.h"

#include <QCoreApplication>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSet>
#include <cmath>

namespace FileSystem {

namespace {
//"__APM_FS__ df" sections
QHash<QString, QString> sections(const QString &text, const QString &marker)
{
    QHash<QString, QString> result;
    QString current;
    QStringList lines;
    for (QString line : text.split('\n'))
        {
            if (line.endsWith('\r'))
                {
                    line.chop(1);
                }
            if (line.startsWith(marker + " "))
                {
                    if (!current.isEmpty())
                        {
                            result.insert(current, lines.join('\n'));
                        }
                    current = line.mid(marker.size() + 1).trimmed();
                    lines.clear();
                    continue;
                }
            lines << line;
        }
    if (!current.isEmpty())
        {
            result.insert(current, lines.join('\n'));
        }
    return result;
}

QString number(double value)
{
    return QString::number(std::round(value * 10) / 10, 'f', 1).remove(QRegularExpression("\\.0$"));
}

QString kb(double value)
{
    return formatBytes(value * 1024);
}
}

// --- partitions ---

QString partitionsCommand()
{
    return "echo __APM_FS__ df; df -k; echo __APM_FS__ mounts; cat /proc/mounts; echo __APM_FS__ end";
}

QList<Partition> parsePartitions(const QString &text)
{
    const QHash<QString, QString> parts = sections(text, "__APM_FS__");
    //mount point -> device, type, options (the first mount of a point wins: that is what df shows)
    QHash<QString, QStringList> mounts;
    for (const QString &line : parts.value("mounts").split('\n'))
        {
            const QStringList fields = line.simplified().split(' ');
            if (fields.size() >= 4 && !mounts.contains(fields[1]))
                {
                    mounts.insert(fields[1], fields);
                }
        }
    QList<Partition> list;
    QSet<QString> seen;
    for (const QString &line : parts.value("df").split('\n'))
        {
            const QStringList fields = line.simplified().split(' ');
            //Filesystem 1K-blocks Used Available Use% Mounted-on
            if (fields.size() < 6 || fields[0] == "Filesystem")
                {
                    continue;
                }
            bool sizeOk = false, usedOk = false, freeOk = false;
            Partition partition;
            partition.device = fields[0];
            partition.sizeKb = fields[1].toDouble(&sizeOk);
            partition.usedKb = fields[2].toDouble(&usedOk);
            partition.freeKb = fields[3].toDouble(&freeOk);
            partition.mount = fields.mid(5).join(' ');
            if (!sizeOk || !usedOk || !freeOk || partition.sizeKb <= 0 || seen.contains(partition.mount))
                {
                    continue;
                }
            seen.insert(partition.mount);
            const QStringList mount = mounts.value(partition.mount);
            if (mount.size() >= 4)
                {
                    partition.type = mount[2];
                    partition.readOnly = mount[3].split(',').contains("ro");
                }
            list << partition;
        }
    return list;
}

// --- disk I/O ---

QString diskMarker()
{
    return "__APM_DISK__";
}

QString diskCommand(int seconds)
{
    return QString("while true; do cat /proc/diskstats; echo %1; sleep %2; done").arg(diskMarker()).arg(qMax(1, seconds));
}

bool isWholeDisk(const QString &name)
{
    static const QRegularExpression whole("^(sd[a-z]+|hd[a-z]+|vd[a-z]+|xvd[a-z]+|mmcblk\\d+|nvme\\d+n\\d+|dm-\\d+|zram\\d+|vnswap\\d+|md\\d+)$");
    return whole.match(name).hasMatch();
}

QList<DiskCounters> parseDiskstats(const QString &text)
{
    QList<DiskCounters> list;
    for (const QString &line : text.split('\n'))
        {
            const QStringList fields = line.simplified().split(' ');
            //major minor name reads merged sectors ms writes merged sectors ms in-flight io-ms weighted-ms ...
            if (fields.size() < 14 || !isWholeDisk(fields[2]))
                {
                    continue;
                }
            DiskCounters counters;
            counters.name = fields[2];
            counters.reads = fields[3].toULongLong();
            counters.readSectors = fields[5].toULongLong();
            counters.writes = fields[7].toULongLong();
            counters.writeSectors = fields[9].toULongLong();
            counters.busyMs = fields[12].toULongLong();
            list << counters;
        }
    return list;
}

QList<DiskRate> diskRates(const QList<DiskCounters> &before, const QList<DiskCounters> &after, double seconds)
{
    QHash<QString, DiskCounters> previous;
    for (const DiskCounters &counters : before)
        {
            previous.insert(counters.name, counters);
        }
    QList<DiskRate> list;
    for (const DiskCounters &now : after)
        {
            DiskRate rate;
            rate.name = now.name;
            const auto found = previous.constFind(now.name);
            if (seconds > 0 && found != previous.constEnd() && now.readSectors >= found->readSectors && now.writeSectors >= found->writeSectors
                && now.reads >= found->reads && now.writes >= found->writes && now.busyMs >= found->busyMs)
                {
                    rate.readKBs = (now.readSectors - found->readSectors) * 512.0 / 1024 / seconds;
                    rate.writeKBs = (now.writeSectors - found->writeSectors) * 512.0 / 1024 / seconds;
                    rate.readsPerS = (now.reads - found->reads) / seconds;
                    rate.writesPerS = (now.writes - found->writes) / seconds;
                    rate.busyPercent = qMin(100.0, (now.busyMs - found->busyMs) / (seconds * 10.0));
                }
            list << rate;
        }
    return list;
}

QStringList activeDisks(const QList<DiskCounters> &counters)
{
    QStringList disks;
    for (const DiskCounters &disk : counters)
        {
            if (disk.reads + disk.writes > 1)
                {
                    disks << disk.name;
                }
        }
    return disks;
}

QString diskCsvHeaders(const QStringList &disks)
{
    QStringList headers{"Time"};
    for (const QString &disk : disks)
        {
            headers << disk + " read kB/s" << disk + " write kB/s" << disk + " busy %";
        }
    return headers.join(',');
}

QString diskCsvLine(const QString &time, const QStringList &disks, const QList<DiskRate> &rates)
{
    QHash<QString, DiskRate> byName;
    for (const DiskRate &rate : rates)
        {
            byName.insert(rate.name, rate);
        }
    const auto value = [](double v) { return v < 0 ? QString("-1") : number(v); };
    QStringList line{time};
    for (const QString &disk : disks)
        {
            const DiskRate rate = byName.value(disk);
            line << value(rate.readKBs) << value(rate.writeKBs) << value(rate.busyPercent);
        }
    return line.join(',');
}

QString diskChartRules(const QStringList &disks)
{
    const auto chart = [&disks](const QString &title, const QString &legend, const QString &axis, const QString &suffix)
    {
        QJsonArray graphs;
        for (const QString &disk : disks)
            {
                graphs.append(QJsonObject{{"name", disk}, {"rule", disk + suffix}});
            }
        return QJsonObject{{"chart", title}, {"description", ""}, {"legend", legend}, {"vaxislabel", axis}, {"graphs", graphs}};
    };
    QJsonArray charts;
    if (!disks.isEmpty())
        {
            charts.append(chart("Read", "Read of each disk", "kB/s", " read kB/s"));
            charts.append(chart("Write", "Write of each disk", "kB/s", " write kB/s"));
            charts.append(chart("Busy", "Time each disk was busy", "percents %", " busy %"));
        }
    return QString::fromUtf8(QJsonDocument(QJsonObject{{"charts", charts}}).toJson(QJsonDocument::Compact));
}

// --- app storage ---

QString formatBytes(double bytes)
{
    const QStringList units{"B", "kB", "MiB", "GiB", "TiB"};
    int unit = 0;
    double value = bytes;
    while (value >= 1024 && unit < units.size() - 1)
        {
            value /= 1024;
            unit++;
        }
    return QString::number(value, 'f', unit == 0 || value >= 100 ? 0 : 1) + " " + units[unit];
}

AppStorage parseAppStorage(const QString &dumpsysDiskstats)
{
    AppStorage storage;
    QHash<QString, QJsonArray> arrays;
    static const QRegularExpression freeLine("^([A-Za-z]+-Free): (\\d+)K / (\\d+)K total = (\\d+)% free$");
    static const QRegularExpression sizeLine("^([A-Za-z ]+ Size): (\\d+)$");
    for (QString line : dumpsysDiskstats.split('\n'))
        {
            line = line.trimmed();
            const int colon = int(line.indexOf(": "));
            if (colon > 0 && line.mid(colon + 2).startsWith('['))
                {
                    arrays.insert(line.left(colon), QJsonDocument::fromJson(line.mid(colon + 2).toUtf8()).array());
                    continue;
                }
            QRegularExpressionMatch match = freeLine.match(line);
            if (match.hasMatch())
                {
                    storage.summary.append({match.captured(1), QCoreApplication::translate("FileSystem", "%1 free of %2 (%3%)")
                                                                   .arg(kb(match.captured(2).toDouble()), kb(match.captured(3).toDouble()), match.captured(4))});
                    continue;
                }
            match = sizeLine.match(line);
            if (match.hasMatch())
                {
                    storage.summary.append({match.captured(1), formatBytes(match.captured(2).toDouble())});
                    continue;
                }
            if (line.startsWith("Latency: "))
                {
                    storage.summary.append({"Latency", line.mid(9)});
                }
        }
    const QJsonArray names = arrays.value("Package Names");
    const QJsonArray apps = arrays.value("App Sizes");
    const QJsonArray data = arrays.value("App Data Sizes");
    const QJsonArray caches = arrays.value("Cache Sizes");
    for (int i = 0; i < names.size(); ++i)
        {
            AppSize app;
            app.package = names[i].toString();
            //sizes as numbers (json doubles: exact up to 2^53)
            app.app = i < apps.size() ? qint64(apps[i].toDouble(-1)) : -1;
            app.data = i < data.size() ? qint64(data[i].toDouble(-1)) : -1;
            app.cache = i < caches.size() ? qint64(caches[i].toDouble(-1)) : -1;
            storage.apps << app;
        }
    return storage;
}

// --- file activity ---

FileEvent parseInotify(const QString &line)
{
    FileEvent event;
    QString text = line;
    if (text.endsWith('\r'))
        {
            text.chop(1);
        }
    const QStringList fields = text.split('\t');
    if (fields.size() < 2 || fields[0].isEmpty())
        {
            return event;
        }
    event.codes = fields[0];
    event.path = fields.size() >= 3 && !fields[2].isEmpty() ? fields[1] + "/" + fields[2] : fields[1];
    return event;
}

QString eventNames(const QString &codes)
{
    static const QHash<QChar, const char *> names{
        {'a', QT_TRANSLATE_NOOP("FileSystem", "read")},          {'c', QT_TRANSLATE_NOOP("FileSystem", "modified")},
        {'e', QT_TRANSLATE_NOOP("FileSystem", "metadata changed")}, {'w', QT_TRANSLATE_NOOP("FileSystem", "closed after writing")},
        {'r', QT_TRANSLATE_NOOP("FileSystem", "opened")},        {'D', QT_TRANSLATE_NOOP("FileSystem", "deleted")},
        {'M', QT_TRANSLATE_NOOP("FileSystem", "moved")},         {'0', QT_TRANSLATE_NOOP("FileSystem", "closed")},
        {'u', QT_TRANSLATE_NOOP("FileSystem", "unmounted")},     {'o', QT_TRANSLATE_NOOP("FileSystem", "too many events, some lost")},
        {'x', QT_TRANSLATE_NOOP("FileSystem", "not watched any more")},
        //toybox's help says "m moved in, y moved out": the kernel's IN_MOVED_FROM is m, IN_MOVED_TO is y (seen on the SM-G930F)
        {'m', QT_TRANSLATE_NOOP("FileSystem", "renamed or moved away (old name)")},
        {'y', QT_TRANSLATE_NOOP("FileSystem", "renamed or moved here (new name)")},     {'n', QT_TRANSLATE_NOOP("FileSystem", "created")},
        {'d', QT_TRANSLATE_NOOP("FileSystem", "deleted")},       {'+', QT_TRANSLATE_NOOP("FileSystem", "opened")},
        {'-', QT_TRANSLATE_NOOP("FileSystem", "closed")}};
    QStringList list;
    for (const QChar code : codes)
        {
            list << (names.contains(code) ? QCoreApplication::translate("FileSystem", names.value(code)) : QString(code));
        }
    return list.join(", ");
}

QString shellQuoted(const QString &path)
{
    QString quoted = path;
    quoted.replace('\\', "\\\\").replace('"', "\\\"").replace('$', "\\$").replace('`', "\\`");
    return "\"" + quoted + "\"";
}

QString watchMarker()
{
    return "__APM_WATCH__";
}

QString watchCommand(const QString &folder, bool subfolders, int maxFolders)
{
    //folders split at line ends only (names have spaces); the folder in double quotes (ProcessActions::asRoot
    //quotes the whole command again for su)
    const QString folders = subfolders ? QString("$(find %1 -type d 2>/dev/null | head -n %2)").arg(shellQuoted(folder), QString::number(maxFolders))
                                       : shellQuoted(folder);
    return QString("trap \"\" PIPE; nl=$(printf \"\\nx\"); IFS=${nl%x}; set -f; d=%1; set --; for x in $d; do set -- \"$@\" \"$x:acewrDMmynd0ux\"; done; "
                   "echo \"%2 $#\"; inotifyd - \"$@\" & w=$!; while sleep 2; do echo %2 || break; done; kill $w")
        .arg(folders, watchMarker());
}

QString filesMarker()
{
    return "__APM_FILES__";
}

QString processFilesCommand(const QString &name, int seconds)
{
    return QString("while true; do for p in $(pidof %1); do echo \"__APM_PROC__ $p\"; ls -l /proc/$p/fd 2>&1; echo __APM_IO__; cat /proc/$p/io 2>&1; done; "
                   "echo %2; sleep %3; done")
        .arg(shellQuoted(name), filesMarker(), QString::number(qMax(1, seconds)));
}

QList<ProcessFiles> parseProcessFiles(const QString &round)
{
    QList<ProcessFiles> list;
    bool io = false;
    for (QString line : round.split('\n'))
        {
            if (line.endsWith('\r'))
                {
                    line.chop(1);
                }
            if (line.startsWith("__APM_PROC__ "))
                {
                    ProcessFiles files;
                    files.pid = line.mid(13).trimmed().toLongLong();
                    list << files;
                    io = false;
                    continue;
                }
            if (list.isEmpty())
                {
                    continue;
                }
            ProcessFiles &files = list.last();
            if (line == "__APM_IO__")
                {
                    io = true;
                    continue;
                }
            if (io)
                {
                    //"cat: /proc/4076/io: Permission denied": not a counter
                    if (line.startsWith("cat: "))
                        {
                            continue;
                        }
                    const int colon = int(line.indexOf(": "));
                    if (colon > 0)
                        {
                            files.io.insert(line.left(colon), line.mid(colon + 2).trimmed().toLongLong());
                        }
                    continue;
                }
            //"ls: /proc/4076/fd: Permission denied"
            if (line.startsWith("ls: "))
                {
                    files.error = line.section(": ", 2).trimmed();
                    continue;
                }
            //"lr-x------ 1 shell shell 64 2026-11-29 14:40 3 -> /system/etc/hosts"
            const int arrow = int(line.indexOf(" -> "));
            if (arrow > 0)
                {
                    bool ok = false;
                    const int fd = line.left(arrow).section(' ', -1).toInt(&ok);
                    if (ok)
                        {
                            files.fds.insert(fd, line.mid(arrow + 4));
                        }
                }
        }
    return list;
}

bool isFile(const QString &target)
{
    return target.startsWith('/') && !target.startsWith("/dev/") && !target.startsWith("/proc/");
}

QList<FileEvent> diffProcessFiles(const QList<ProcessFiles> &before, const QList<ProcessFiles> &after)
{
    QHash<qint64, ProcessFiles> previous;
    for (const ProcessFiles &files : before)
        {
            previous.insert(files.pid, files);
        }
    QList<FileEvent> events;
    for (const ProcessFiles &now : after)
        {
            const ProcessFiles old = previous.value(now.pid);
            const auto targets = [](const ProcessFiles &files)
            {
                QStringList list;
                for (const QString &target : files.fds)
                    {
                        if (isFile(target))
                            {
                                list << target;
                            }
                    }
                return list;
            };
            QStringList was = targets(old);
            const QStringList is = targets(now);
            //the same file open twice and once later: one closed
            QStringList remaining = was;
            for (const QString &target : is)
                {
                    if (!remaining.removeOne(target))
                        {
                            events.append({"+", target, now.pid});
                        }
                }
            for (const QString &target : remaining)
                {
                    events.append({"-", target, now.pid});
                }
        }
    //a process that ended closed all its files
    QSet<qint64> alive;
    for (const ProcessFiles &now : after)
        {
            alive.insert(now.pid);
        }
    for (const ProcessFiles &old : before)
        {
            if (!alive.contains(old.pid))
                {
                    for (const QString &target : old.fds)
                        {
                            if (isFile(target))
                                {
                                    events.append({"-", target, old.pid});
                                }
                        }
                }
        }
    return events;
}

} // namespace FileSystem
