/* Author: Yuriy Kuzin
 * Threads of one process: /proc/PID/task/<tid>/stat read every few seconds by one adb shell,
 * CPU of each thread from the deltas (top -H shows one thread on toybox 0.7, /proc works everywhere).
 */
#ifndef THREADMONITOR_H
#define THREADMONITOR_H

#include <QHash>
#include <QObject>
#include <QProcess>
#include <QStandardItemModel>
#include "adbclient.h"
#include "cpustats.h"

namespace ThreadStats {

//one /proc/<pid>/task/<tid>/stat line
struct Task
{
    qint64 tid = -1;
    QString name;
    QString state;
    quint64 ticks = 0;   //utime + stime, jiffies
    int priority = 0;
    int nice = 0;
    int processor = -1;  //the core it ran on last
};

struct Round
{
    //the "cpu" line of /proc/stat, jiffies of all online cores: read before and after the threads' files
    //(222 of them take a while, the threads run meanwhile), the middle of the two is their moment
    double cpuTotal = 0;
    int cpuCount = 0;      //online cores (cpuN lines)
    QList<Task> tasks;
};

QString marker();
QString streamCommand(qint64 pid, int seconds);
//"tid (name, maybe with spaces or parentheses) S ..." — the name ends at the last ')'
Task parseTask(const QString &line);
Round parseRound(const QString &text);
//CPU % of each thread between two rounds, 100 = one core busy (as top's %CPU); -1 when unknown
QHash<qint64, double> load(const Round &before, const Round &after);

} // namespace ThreadStats

class ThreadMonitor : public QObject
{
    Q_OBJECT
public:
    ThreadMonitor(AdbClient *adbClient, QObject *parent = nullptr);
    ~ThreadMonitor();

    //TID, Name, State, CPU %, CPU time s, Priority, Nice, Core
    QStandardItemModel *model() const { return threads_model; }
    bool isRunning() const { return stream->state() != QProcess::NotRunning; }
    void start(const QString &serial, qint64 pid, int seconds);
    void stop();
    //one round of the output (without the marker): the threads updated in place, ended ones removed
    void applyRound(const QString &text);

signals:
    //why: empty when stopped by stop()
    void stopped(const QString &why);
    void updated();

private:
    void read();

    AdbClient *adb;
    QProcess *stream;
    QString buffer;
    bool stopping = false;
    //stopped to be started again: no stopped() for it
    bool restarting = false;
    QStandardItemModel *threads_model;
    ThreadStats::Round previous;
};

#endif // THREADMONITOR_H
