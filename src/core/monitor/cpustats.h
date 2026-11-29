/* Author: Yuriy Kuzin
 * CPU of the device: load from /proc/stat deltas, frequency and governor of each core, temperatures;
 * the commands that read them on the device and the parsers of their output.
 */
#ifndef CPUSTATS_H
#define CPUSTATS_H

#include <QList>
#include <QString>
#include <QStringList>

namespace CpuStats {

//one "cpu" or "cpuN" line of /proc/stat, in jiffies
struct Times
{
    QString name;
    quint64 user = 0, nice = 0, system = 0, idle = 0, iowait = 0, irq = 0, softirq = 0, steal = 0;
    quint64 total() const { return user + nice + system + idle + iowait + irq + softirq + steal; }
    quint64 idleAll() const { return idle + iowait; }
};

//load between two readings, percent of the cpu (0..100); -1 when it can't be told (offline, no time passed)
struct Load
{
    QString name;
    double total = -1, user = -1, system = -1, iowait = -1;
};

//one core: online, frequencies in kHz (-1 unknown), governor (empty unknown)
struct Core
{
    int index = -1;
    bool online = false;
    qint64 curKHz = -1, minKHz = -1, maxKHz = -1;
    QString governor;
};

struct Thermal
{
    QString sensor;
    double celsius = 0;
};

//one round of the device's output
struct Round
{
    QList<Times> times;
    QList<Core> cores;
    QList<Thermal> thermal;
};

//the end of every round of the monitor's output
QString marker();
//the device side: one round (proc/stat, cores, readable temperatures, the marker) every `seconds`, until the pipe closes
QString streamCommand(int seconds);

QList<Times> parseProcStat(const QString &text);
QList<Core> parseCores(const QString &text);
//"zone <temp> <type>": millidegrees (most kernels) or degrees
QList<Thermal> parseThermal(const QString &text);
Round parseRound(const QString &text);
//per name of `after` ("cpu", "cpu0"...); a core that is not in `before` (just came online) gets -1
QList<Load> load(const QList<Times> &before, const QList<Times> &after);

//csv/chart columns of a round: "Time,CPU %,CPU user %,...,cpu0 %,...,cpu0 MHz,...,<sensor> C"
//(every core the device has, online or not: the columns stay the same while cores come and go)
QString csvHeaders(const QList<Core> &cores, const QList<Thermal> &thermal);
QString csvLine(const QString &time, const QList<Load> &loads, const QList<Core> &cores, const QList<Thermal> &thermal);
//chart rules (the json of chart_rules.json) for these columns: total, per core load, per core frequency, temperatures
QString chartRules(const QList<Core> &cores, const QList<Thermal> &thermal);
//a sensor name usable as a column (no commas, no chart rule operators)
QString columnName(const QString &sensor);

//toybox top counts every core as 100% ("800%cpu"): the CPU(...) and %CPU columns of a top monitor row
//divided by the number of cores (CPU(cpu)/100), so 100% is the whole device; other tops are returned as they are
void normaliseTopRow(const QString &headersList, QString &dataLine);

} // namespace CpuStats

#endif // CPUSTATS_H
