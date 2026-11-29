/* Author: Yuriy Kuzin
 */
#include "cpustats.h"

#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <cmath>

namespace CpuStats {

namespace {
//a number for the csv: one decimal, "12" not "12.0"
QString number(double value)
{
    return QString::number(std::round(value * 10) / 10, 'f', 1).remove(QRegularExpression("\\.0$"));
}

QJsonObject chart(const QString &title, const QString &legend, const QString &axis, const QList<QPair<QString, QString>> &graphs)
{
    QJsonArray list;
    for (const auto &graph : graphs)
        {
            list.append(QJsonObject{{"name", graph.first}, {"rule", graph.second}});
        }
    return QJsonObject{{"chart", title}, {"description", ""}, {"legend", legend}, {"vaxislabel", axis}, {"graphs", list}};
}
}

QString marker()
{
    return "__APM_CPU__";
}

QString streamCommand(int seconds)
{
    //cpu0 has no "online" on most devices (it can't go offline); an offline core has no cpufreq;
    //the thermal zones need root on many devices: only the readable ones are listed
    return QString("while true; do grep '^cpu' /proc/stat; "
                   "for c in /sys/devices/system/cpu/cpu[0-9]*; do echo \"core ${c##*cpu} $(cat $c/online 2>/dev/null || echo 1) "
                   "$(cat $c/cpufreq/scaling_cur_freq 2>/dev/null || echo -) $(cat $c/cpufreq/cpuinfo_min_freq 2>/dev/null || echo -) "
                   "$(cat $c/cpufreq/cpuinfo_max_freq 2>/dev/null || echo -) $(cat $c/cpufreq/scaling_governor 2>/dev/null || echo -)\"; done; "
                   "for z in /sys/class/thermal/thermal_zone*; do t=$(cat $z/temp 2>/dev/null) && echo \"zone $t $(cat $z/type 2>/dev/null)\"; done; "
                   "echo %1; sleep %2; done")
        .arg(marker())
        .arg(qMax(1, seconds));
}

QList<Times> parseProcStat(const QString &text)
{
    QList<Times> list;
    const QStringList lines = text.split('\n');
    for (const QString &line : lines)
        {
            const QStringList parts = line.simplified().split(' ');
            if (parts.size() < 5 || !parts[0].startsWith("cpu"))
                {
                    continue;
                }
            Times times;
            times.name = parts[0];
            quint64 *fields[] = {&times.user, &times.nice, &times.system, &times.idle, &times.iowait, &times.irq, &times.softirq, &times.steal};
            for (int i = 0; i < 8 && i + 1 < parts.size(); ++i)
                {
                    *fields[i] = parts[i + 1].toULongLong();
                }
            list << times;
        }
    return list;
}

QList<Core> parseCores(const QString &text)
{
    QList<Core> list;
    const QStringList lines = text.split('\n');
    for (const QString &line : lines)
        {
            const QStringList parts = line.simplified().split(' ');
            if (parts.size() < 3 || parts[0] != "core")
                {
                    continue;
                }
            Core core;
            bool ok = false;
            core.index = parts[1].toInt(&ok);
            if (!ok)
                {
                    continue;
                }
            core.online = parts[2] == "1";
            const auto kHz = [&parts](int i) -> qint64
            {
                bool isNumber = false;
                const qint64 value = i < parts.size() ? parts[i].toLongLong(&isNumber) : -1;
                return isNumber ? value : -1;
            };
            core.curKHz = kHz(3);
            core.minKHz = kHz(4);
            core.maxKHz = kHz(5);
            core.governor = parts.size() > 6 && parts[6] != "-" ? parts[6] : QString();
            list << core;
        }
    std::sort(list.begin(), list.end(), [](const Core &a, const Core &b) { return a.index < b.index; });
    return list;
}

QList<Thermal> parseThermal(const QString &text)
{
    QList<Thermal> list;
    QHash<QString, int> seen;
    const QStringList lines = text.split('\n');
    for (const QString &line : lines)
        {
            const QStringList parts = line.simplified().split(' ');
            if (parts.size() < 2 || parts[0] != "zone")
                {
                    continue;
                }
            bool ok = false;
            const double raw = parts[1].toDouble(&ok);
            if (!ok)
                {
                    continue;
                }
            Thermal thermal;
            QString sensor = parts.size() > 2 ? parts.mid(2).join(' ') : QString("zone");
            //the same type more than once (several "tsens_tz_sensor"): numbered
            const int count = seen.value(sensor);
            seen.insert(sensor, count + 1);
            thermal.sensor = count > 0 ? sensor + "_" + QString::number(count + 1) : sensor;
            //millidegrees, some kernels give degrees (or tenths)
            thermal.celsius = std::abs(raw) >= 1000 ? raw / 1000 : (std::abs(raw) >= 200 ? raw / 10 : raw);
            list << thermal;
        }
    return list;
}

Round parseRound(const QString &text)
{
    return Round{parseProcStat(text), parseCores(text), parseThermal(text)};
}

QList<Load> load(const QList<Times> &before, const QList<Times> &after)
{
    QHash<QString, Times> previous;
    for (const Times &times : before)
        {
            previous.insert(times.name, times);
        }
    QList<Load> list;
    for (const Times &now : after)
        {
            Load load;
            load.name = now.name;
            const auto found = previous.constFind(now.name);
            if (found != previous.constEnd() && now.total() > found->total())
                {
                    const double total = double(now.total() - found->total());
                    const auto share = [total](quint64 a, quint64 b) { return a >= b ? 100.0 * double(a - b) / total : 0.0; };
                    const double idle = share(now.idleAll(), found->idleAll());
                    load.total = qBound(0.0, 100.0 - idle, 100.0);
                    load.user = qBound(0.0, share(now.user + now.nice, found->user + found->nice), 100.0);
                    load.system = qBound(0.0, share(now.system + now.irq + now.softirq, found->system + found->irq + found->softirq), 100.0);
                    load.iowait = qBound(0.0, share(now.iowait, found->iowait), 100.0);
                }
            list << load;
        }
    return list;
}

QString columnName(const QString &sensor)
{
    QString name = sensor;
    name.replace(QRegularExpression("[^A-Za-z0-9_.-]+"), "_");
    return name.isEmpty() ? QString("sensor") : name;
}

QString csvHeaders(const QList<Core> &cores, const QList<Thermal> &thermal)
{
    QStringList headers{"Time", "CPU %", "CPU user %", "CPU system %", "CPU iowait %"};
    for (const Core &core : cores)
        {
            headers << QString("cpu%1 %").arg(core.index);
        }
    for (const Core &core : cores)
        {
            headers << QString("cpu%1 MHz").arg(core.index);
        }
    for (const Thermal &sensor : thermal)
        {
            headers << columnName(sensor.sensor) + " C";
        }
    return headers.join(',');
}

QString csvLine(const QString &time, const QList<Load> &loads, const QList<Core> &cores, const QList<Thermal> &thermal)
{
    QHash<QString, Load> byName;
    for (const Load &load : loads)
        {
            byName.insert(load.name, load);
        }
    //unknown (offline core, the first round): -1, the charts leave a gap
    const auto value = [](double v) { return v < 0 ? QString("-1") : number(v); };
    const Load all = byName.value("cpu");
    QStringList line{time, value(all.total), value(all.user), value(all.system), value(all.iowait)};
    for (const Core &core : cores)
        {
            const auto found = byName.constFind(QString("cpu%1").arg(core.index));
            line << (core.online && found != byName.constEnd() ? value(found->total) : QString("-1"));
        }
    for (const Core &core : cores)
        {
            line << (core.online && core.curKHz > 0 ? number(core.curKHz / 1000.0) : QString("-1"));
        }
    for (const Thermal &sensor : thermal)
        {
            line << number(sensor.celsius);
        }
    return line.join(',');
}

QString chartRules(const QList<Core> &cores, const QList<Thermal> &thermal)
{
    QJsonArray charts;
    charts.append(chart("CPU", "CPU load of the device", "percents %",
                        {{"Total", "CPU %"}, {"User", "CPU user %"}, {"System", "CPU system %"}, {"IO wait", "CPU iowait %"}}));
    QList<QPair<QString, QString>> load;
    QList<QPair<QString, QString>> frequency;
    for (const Core &core : cores)
        {
            load.append({QString("cpu%1").arg(core.index), QString("cpu%1 %").arg(core.index)});
            frequency.append({QString("cpu%1").arg(core.index), QString("cpu%1 MHz").arg(core.index)});
        }
    if (!cores.isEmpty())
        {
            charts.append(chart("Cores", "Load of each core", "percents %", load));
            charts.append(chart("Frequency", "Frequency of each core", "MHz", frequency));
        }
    QList<QPair<QString, QString>> temperature;
    for (const Thermal &sensor : thermal)
        {
            temperature.append({columnName(sensor.sensor), columnName(sensor.sensor) + " C"});
        }
    if (!temperature.isEmpty())
        {
            charts.append(chart("Temperature", "Temperatures", "°C", temperature));
        }
    return QString::fromUtf8(QJsonDocument(QJsonObject{{"charts", charts}}).toJson(QJsonDocument::Compact));
}

void normaliseTopRow(const QString &headersList, QString &dataLine)
{
    const QStringList headers = headersList.split(',');
    QStringList values = dataLine.split(',');
    if (headers.size() != values.size())
        {
            return;
        }
    const int all = int(headers.indexOf("CPU(cpu)"));
    bool ok = false;
    const double cores = all >= 0 ? values[all].toDouble(&ok) / 100.0 : 0;
    if (!ok || cores <= 1)
        {
            return;
        }
    for (int i = 0; i < headers.size(); ++i)
        {
            if (headers[i].startsWith("CPU(") || headers[i] == "%CPU" || headers[i] == "CPU%")
                {
                    bool isNumber = false;
                    const double value = values[i].toDouble(&isNumber);
                    if (isNumber)
                        {
                            values[i] = number(value / cores);
                        }
                }
        }
    dataLine = values.join(',');
}

} // namespace CpuStats
