/* Author: Yuriy Kuzin
 * Disk I/O monitor: /proc/diskstats every few seconds by one adb shell; read/write rate and busy time
 * of each disk into the model, a csv log and newData for the charts.
 */
#ifndef DISKIOMONITOR_H
#define DISKIOMONITOR_H

#include <QElapsedTimer>
#include <QObject>
#include <QProcess>
#include <QStandardItemModel>
#include "adbclient.h"
#include "apppaths.h"
#include "devicesession.h"
#include "filesystem.h"

class DiskIoMonitor : public QObject
{
    Q_OBJECT
public:
    DiskIoMonitor(AdbClient *adbClient, const DeviceSession *deviceSession, QObject *parent = nullptr);
    ~DiskIoMonitor();

    //a row per disk: Disk, Read kB/s, Write kB/s, Reads/s, Writes/s, Busy %, Read since boot, Written since boot
    QStandardItemModel *model() const { return disks_model; }
    bool isRunning() const { return stream->state() != QProcess::NotRunning; }
    void start(int seconds);
    void stop();
    void setSessionFolder(const QString &folder) { sessionFolder = folder; }
    QString logFolder() const { return AppPaths::sessionDir(sessionFolder); }
    void setLogEnabled(bool enabled) { logEnabled = enabled; }

    //one round (without the marker) read `seconds` after the one before
    void applyRound(const QString &text, const QString &time, double seconds);

signals:
    void started();
    void stopped(const QString &why);
    void layoutChanged(const QString &chartRules);
    void newData(QString headersList, QString dataList);
    void updated();

private:
    void read();

    AdbClient *adb;
    const DeviceSession *session;
    QProcess *stream;
    QString buffer;
    bool stopping = false;
    //stopped to be started again: no stopped() for it
    bool restarting = false;
    QStandardItemModel *disks_model;
    QList<FileSystem::DiskCounters> previous;
    QStringList disks;
    QElapsedTimer sinceLast;
    QString sessionFolder;
    bool logEnabled = true;
};

#endif // DISKIOMONITOR_H
