/* Author: Yuriy Kuzin
 * The device's file system: partitions (df + /proc/mounts), disk I/O (/proc/diskstats deltas),
 * app storage (dumpsys diskstats), file activity (inotifyd on folders, the open files of a process).
 */
#ifndef FILESYSTEM_H
#define FILESYSTEM_H

#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>

namespace FileSystem {

// --- partitions ---
struct Partition
{
    QString device;
    QString mount;
    QString type;     //from /proc/mounts, empty when not there
    bool readOnly = false;
    double sizeKb = 0, usedKb = 0, freeKb = 0;
};
//"df", "mounts" after "__APM_FS__ <name>" lines
QString partitionsCommand();
QList<Partition> parsePartitions(const QString &text);

// --- disk I/O ---
//one line of /proc/diskstats (sectors are 512 bytes whatever the device)
struct DiskCounters
{
    QString name;
    quint64 reads = 0, readSectors = 0, writes = 0, writeSectors = 0, busyMs = 0;
};
//per second between two readings; -1 unknown (the first reading, counters went back)
struct DiskRate
{
    QString name;
    double readKBs = -1, writeKBs = -1, readsPerS = -1, writesPerS = -1, busyPercent = -1;
};
QString diskMarker();
QString diskCommand(int seconds);
//whole disks (sda, mmcblk0, nvme0n1, dm-1, zram0, vda...), not their partitions (sda1, mmcblk0p3), not loop/ram
bool isWholeDisk(const QString &name);
QList<DiskCounters> parseDiskstats(const QString &text);
QList<DiskRate> diskRates(const QList<DiskCounters> &before, const QList<DiskCounters> &after, double seconds);
//disks that did nothing since boot (no reads or writes) are left out of the table and the charts
QStringList activeDisks(const QList<DiskCounters> &counters);
QString diskCsvHeaders(const QStringList &disks);
QString diskCsvLine(const QString &time, const QStringList &disks, const QList<DiskRate> &rates);
QString diskChartRules(const QStringList &disks);

// --- app storage ---
struct AppSize
{
    QString package;
    qint64 app = -1, data = -1, cache = -1;  //bytes, -1 not told (Android 8 has no data sizes)
    qint64 total() const { return qMax<qint64>(0, app) + qMax<qint64>(0, data) + qMax<qint64>(0, cache); }
};
struct AppStorage
{
    QList<AppSize> apps;
    //"Data-Free", "App Size"... as dumpsys names them, the values made readable
    QList<QPair<QString, QString>> summary;
};
AppStorage parseAppStorage(const QString &dumpsysDiskstats);
//bytes -> "1.5 MiB"
QString formatBytes(double bytes);

// --- file activity ---
struct FileEvent
{
    QString codes;    //inotifyd's letters ("n", "cw"...), "+"/"-" for a file a process opened/closed
    QString path;     //the folder and the file in it, or the file a process has open
    qint64 pid = -1;  //the process mode
};
//"n\t/sdcard/Download\tfile.txt" (a file in the folder) or "c\t/sdcard/Download/file.txt" (the file itself)
FileEvent parseInotify(const QString &line);
//"created", "modified, closed after writing"...
QString eventNames(const QString &codes);
//a path inside double quotes for sh
QString shellQuoted(const QString &path);
QString watchMarker();
//inotifyd on the folder (its subfolders too, at most maxFolders); ends itself when adb goes away
QString watchCommand(const QString &folder, bool subfolders, int maxFolders = 500);

struct ProcessFiles
{
    qint64 pid = -1;
    QString error;           //"Permission denied", "No such file or directory"... ; the files then aren't known
    QMap<int, QString> fds;  //fd -> what it points to
    QMap<QString, qint64> io;
};
QString filesMarker();
//the open files and io of every process with that name, every `seconds` (a restarted app is found again)
QString processFilesCommand(const QString &name, int seconds);
QList<ProcessFiles> parseProcessFiles(const QString &round);
//files opened and closed between two rounds (files of a process seen for the first time count as opened)
QList<FileEvent> diffProcessFiles(const QList<ProcessFiles> &before, const QList<ProcessFiles> &after);
//pipes, sockets, anon inodes: not files
bool isFile(const QString &target);

} // namespace FileSystem

#endif // FILESYSTEM_H
