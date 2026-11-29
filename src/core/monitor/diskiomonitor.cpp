/* Author: Yuriy Kuzin
 */
#include "diskiomonitor.h"

#include <QTextStream>
#include "parsers.h"
#include "statscsv.h"
#include "timestamp.h"

namespace {
QStandardItem *numberItem(double value)
{
    auto *item = new QStandardItem();
    if (value >= 0)
        {
            item->setData(QString::number(value, 'f', 1).toDouble(), Qt::DisplayRole);
        }
    item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    return item;
}
}

DiskIoMonitor::DiskIoMonitor(AdbClient *adbClient, const DeviceSession *deviceSession, QObject *parent)
    : QObject(parent), adb(adbClient), session(deviceSession)
{
    disks_model = new QStandardItemModel(0, 0, this);
    disks_model->setHorizontalHeaderLabels({tr("Disk"), tr("Read kB/s"), tr("Write kB/s"), tr("Reads/s"), tr("Writes/s"), tr("Busy %"),
                                            tr("Read since boot"), tr("Written since boot")});
    stream = new QProcess(this);
    stream->setProcessChannelMode(QProcess::MergedChannels);
    connect(stream, &QProcess::readyRead, this, &DiskIoMonitor::read);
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

DiskIoMonitor::~DiskIoMonitor()
{
    stream->disconnect(this);
}

void DiskIoMonitor::start(int seconds)
{
    restarting = isRunning();
    stop();
    restarting = false;
    buffer.clear();
    previous.clear();
    sinceLast.invalidate();
    const QStringList arguments{"-s", session->serial, "shell", FileSystem::diskCommand(seconds)};
    QTextStream(stdout) << "disk io: " << arguments.join(' ') << Qt::endl;
    stream->start(adb->binary(), arguments);
    emit started();
}

void DiskIoMonitor::stop()
{
    if (stream->state() != QProcess::NotRunning)
        {
            stopping = true;
            stream->kill();
            stream->waitForFinished(3000);
        }
}

void DiskIoMonitor::read()
{
    buffer += QString::fromUtf8(stream->readAll());
    for (const QString &round : parsers::takeFrames(buffer, FileSystem::diskMarker()))
        {
            //the time between the readings as they arrive (the device's sleep plus its work)
            double seconds = 0;
            if (sinceLast.isValid())
                {
                    seconds = sinceLast.restart() / 1000.0;
                }
            else
                {
                    sinceLast.start();
                }
            applyRound(round, Timestamp::now(), seconds);
        }
}

void DiskIoMonitor::applyRound(const QString &text, const QString &time, double seconds)
{
    const QList<FileSystem::DiskCounters> counters = FileSystem::parseDiskstats(text);
    if (counters.isEmpty())
        {
            return;
        }
    const QList<FileSystem::DiskRate> rates = FileSystem::diskRates(previous, counters, seconds);
    const bool first = previous.isEmpty();
    previous = counters;
    const QStringList active = FileSystem::activeDisks(counters);
    if (active != disks)
        {
            disks = active;
            disks_model->setRowCount(0);
            emit layoutChanged(FileSystem::diskChartRules(disks));
        }
    QHash<QString, FileSystem::DiskRate> rateOf;
    for (const FileSystem::DiskRate &rate : rates)
        {
            rateOf.insert(rate.name, rate);
        }
    QHash<QString, FileSystem::DiskCounters> countersOf;
    for (const FileSystem::DiskCounters &disk : counters)
        {
            countersOf.insert(disk.name, disk);
        }
    for (int row = 0; row < disks.size(); ++row)
        {
            const FileSystem::DiskRate rate = rateOf.value(disks[row]);
            const FileSystem::DiskCounters total = countersOf.value(disks[row]);
            const QList<QStandardItem *> items{new QStandardItem(disks[row]), numberItem(rate.readKBs), numberItem(rate.writeKBs),
                                               numberItem(rate.readsPerS), numberItem(rate.writesPerS), numberItem(rate.busyPercent),
                                               new QStandardItem(FileSystem::formatBytes(total.readSectors * 512.0)),
                                               new QStandardItem(FileSystem::formatBytes(total.writeSectors * 512.0))};
            if (row >= disks_model->rowCount())
                {
                    disks_model->appendRow(items);
                    continue;
                }
            for (int column = 0; column < items.size(); ++column)
                {
                    QStandardItem *item = disks_model->item(row, column);
                    if (item && item->data(Qt::DisplayRole) == items[column]->data(Qt::DisplayRole))
                        {
                            delete items[column];
                        }
                    else
                        {
                            disks_model->setItem(row, column, items[column]);
                        }
                }
        }
    if (!first)
        {
            const QString headers = FileSystem::diskCsvHeaders(disks);
            const QString line = FileSystem::diskCsvLine(time, disks, rates);
            if (logEnabled)
                {
                    StatsCsv::write(sessionFolder, "diskio", line, headers);
                }
            emit newData(headers, line);
        }
    emit updated();
}
