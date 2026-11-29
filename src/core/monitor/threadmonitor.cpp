/* Author: Yuriy Kuzin
 */
#include "threadmonitor.h"

#include <QHash>
#include <QSet>
#include <QTextStream>
#include "parsers.h"

namespace ThreadStats {

QString marker()
{
    return "__APM_THREADS__";
}

QString streamCommand(qint64 pid, int seconds)
{
    //the process gone: the loop ends, and so does adb
    return QString("while [ -d /proc/%1 ]; do grep '^cpu' /proc/stat; cat /proc/%1/task/*/stat 2>/dev/null; echo; grep '^cpu ' /proc/stat; "
                   "echo %2; sleep %3; done; "
                   "echo 'process %1 ended'")
        .arg(pid)
        .arg(marker())
        .arg(qMax(1, seconds));
}

Task parseTask(const QString &line)
{
    Task task;
    const int open = int(line.indexOf('('));
    const int close = int(line.lastIndexOf(')'));
    if (open < 1 || close < open)
        {
            return task;
        }
    bool ok = false;
    const qint64 tid = line.left(open).trimmed().toLongLong(&ok);
    //after the name: state (field 3), ..., utime 14, stime 15, priority 18, nice 19, ..., processor 39
    const QStringList fields = line.mid(close + 1).simplified().split(' ');
    if (!ok || fields.size() < 17)
        {
            return task;
        }
    task.tid = tid;
    task.name = line.mid(open + 1, close - open - 1);
    task.state = fields[0];
    task.ticks = fields[11].toULongLong() + fields[12].toULongLong();
    task.priority = fields[15].toInt();
    task.nice = fields[16].toInt();
    task.processor = fields.size() > 36 ? fields[36].toInt() : -1;
    return task;
}

Round parseRound(const QString &text)
{
    Round round;
    quint64 totals = 0;
    int readings = 0;
    const QStringList lines = text.split('\n');
    for (const QString &line : lines)
        {
            if (line.startsWith("cpu"))
                {
                    const QList<CpuStats::Times> times = CpuStats::parseProcStat(line);
                    if (!times.isEmpty() && times[0].name == "cpu")
                        {
                            totals += times[0].total();
                            readings++;
                        }
                    else if (!times.isEmpty())
                        {
                            round.cpuCount++;
                        }
                    continue;
                }
            const Task task = parseTask(line.trimmed());
            if (task.tid >= 0)
                {
                    round.tasks << task;
                }
        }
    round.cpuTotal = readings > 0 ? double(totals) / readings : 0;
    return round;
}

QHash<qint64, double> load(const Round &before, const Round &after)
{
    QHash<qint64, double> result;
    QHash<qint64, quint64> ticks;
    for (const Task &task : before.tasks)
        {
            ticks.insert(task.tid, task.ticks);
        }
    //jiffies of one core in this time
    const double core = after.cpuCount > 0 && after.cpuTotal > before.cpuTotal && before.cpuTotal > 0
                            ? (after.cpuTotal - before.cpuTotal) / after.cpuCount
                            : 0;
    for (const Task &task : after.tasks)
        {
            const auto found = ticks.constFind(task.tid);
            if (core <= 0 || found == ticks.constEnd() || task.ticks < *found)
                {
                    result.insert(task.tid, -1);
                }
            else
                {
                    //one thread runs on one core at a time: above 100 is what is left of the timing
                    result.insert(task.tid, qMin(100.0, 100.0 * double(task.ticks - *found) / core));
                }
        }
    return result;
}

} // namespace ThreadStats

ThreadMonitor::ThreadMonitor(AdbClient *adbClient, QObject *parent) : QObject(parent), adb(adbClient)
{
    threads_model = new QStandardItemModel(0, 0, this);
    threads_model->setHorizontalHeaderLabels({tr("TID"), tr("Name"), tr("State"), tr("CPU %"), tr("CPU time s"), tr("Priority"), tr("Nice"), tr("Core")});
    stream = new QProcess(this);
    stream->setProcessChannelMode(QProcess::MergedChannels);
    connect(stream, &QProcess::readyRead, this, &ThreadMonitor::read);
    connect(stream, &QProcess::finished, this, [this](int exitCode)
    {
        const bool asked = stopping;
        stopping = false;
        //started again (another interval or target): the old one ending is no stop
        if (restarting)
            {
                buffer.clear();
                return;
            }
        const QString rest = buffer.trimmed();
        buffer.clear();
        emit stopped(asked ? QString() : (rest.isEmpty() ? tr("adb ended (exit code %1)").arg(exitCode) : rest.right(300)));
    });
}

ThreadMonitor::~ThreadMonitor()
{
    stream->disconnect(this);
}

void ThreadMonitor::start(const QString &serial, qint64 pid, int seconds)
{
    restarting = isRunning();
    stop();
    restarting = false;
    buffer.clear();
    previous = ThreadStats::Round();
    threads_model->setRowCount(0);
    const QStringList arguments{"-s", serial, "shell", ThreadStats::streamCommand(pid, seconds)};
    QTextStream(stdout) << "threads: " << arguments.join(' ') << Qt::endl;
    stream->start(adb->binary(), arguments);
}

void ThreadMonitor::stop()
{
    if (stream->state() != QProcess::NotRunning)
        {
            stopping = true;
            stream->kill();
            stream->waitForFinished(3000);
        }
}

void ThreadMonitor::read()
{
    buffer += QString::fromUtf8(stream->readAll());
    const QStringList rounds = parsers::takeFrames(buffer, ThreadStats::marker());
    for (const QString &round : rounds)
        {
            applyRound(round);
        }
}

void ThreadMonitor::applyRound(const QString &text)
{
    const ThreadStats::Round round = ThreadStats::parseRound(text);
    if (round.tasks.isEmpty())
        {
            return;
        }
    const QHash<qint64, double> loads = ThreadStats::load(previous, round);
    previous = round;
    const auto number = [](const QVariant &value)
    {
        auto *item = new QStandardItem();
        item->setData(value, Qt::DisplayRole);
        item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        return item;
    };
    QHash<qint64, int> rows;
    for (int row = 0; row < threads_model->rowCount(); ++row)
        {
            rows.insert(threads_model->index(row, 0).data().toLongLong(), row);
        }
    QSet<qint64> alive;
    for (const ThreadStats::Task &task : round.tasks)
        {
            alive.insert(task.tid);
            const double cpu = loads.value(task.tid, -1);
            //CPU time: jiffies are 1/100 s on Android (USER_HZ)
            const QList<QVariant> values{task.tid, task.name, task.state, cpu < 0 ? QVariant() : QVariant(QString::number(cpu, 'f', 1).toDouble()),
                                         QString::number(task.ticks / 100.0, 'f', 2).toDouble(), task.priority, task.nice,
                                         task.processor < 0 ? QVariant() : QVariant(task.processor)};
            const auto found = rows.constFind(task.tid);
            if (found == rows.constEnd())
                {
                    QList<QStandardItem *> items;
                    for (int column = 0; column < values.size(); ++column)
                        {
                            items << (column == 1 || column == 2 ? new QStandardItem(values[column].toString()) : number(values[column]));
                        }
                    threads_model->appendRow(items);
                    continue;
                }
            for (int column = 0; column < values.size(); ++column)
                {
                    QStandardItem *item = threads_model->item(*found, column);
                    if (item && item->data(Qt::DisplayRole) != values[column])
                        {
                            item->setData(values[column], Qt::DisplayRole);
                        }
                }
        }
    for (int row = threads_model->rowCount() - 1; row >= 0; --row)
        {
            if (!alive.contains(threads_model->index(row, 0).data().toLongLong()))
                {
                    threads_model->removeRow(row);
                }
        }
    emit updated();
}
