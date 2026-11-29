/* Author: Yuriy Kuzin
 */
#include "cpumonitor.h"

#include <QTextStream>
#include "parsers.h"
#include "statscsv.h"
#include "timestamp.h"

namespace {
QStandardItem *numberItem(double value, int decimals = 1)
{
    auto *item = new QStandardItem();
    if (value >= 0)
        {
            item->setData(decimals == 0 ? QVariant(qint64(value)) : QVariant(QString::number(value, 'f', decimals).toDouble()), Qt::DisplayRole);
        }
    item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    return item;
}
}

CpuMonitor::CpuMonitor(AdbClient *adbClient, const DeviceSession *deviceSession, QObject *parent)
    : QObject(parent), adb(adbClient), session(deviceSession)
{
    cores_model = new QStandardItemModel(0, 0, this);
    cores_model->setHorizontalHeaderLabels({tr("Core"), tr("Online"), tr("Load %"), tr("User %"), tr("System %"), tr("IO wait %"),
                                            tr("MHz"), tr("Min MHz"), tr("Max MHz"), tr("Governor")});
    thermal_model = new QStandardItemModel(0, 0, this);
    thermal_model->setHorizontalHeaderLabels({tr("Sensor"), tr("°C")});
    stream = new QProcess(this);
    stream->setProcessChannelMode(QProcess::MergedChannels);
    connect(stream, &QProcess::readyRead, this, &CpuMonitor::read);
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

CpuMonitor::~CpuMonitor()
{
    stream->disconnect(this);
}

void CpuMonitor::start(int seconds)
{
    restarting = isRunning();
    stop();
    restarting = false;
    buffer.clear();
    previous.clear();
    const QStringList arguments{"-s", session->serial, "shell", CpuStats::streamCommand(seconds)};
    QTextStream(stdout) << "cpu monitor: " << arguments.join(' ') << Qt::endl;
    stream->start(adb->binary(), arguments);
    emit started();
}

void CpuMonitor::stop()
{
    if (stream->state() != QProcess::NotRunning)
        {
            stopping = true;
            //the loop on the device ends at its next write into the closed pipe
            stream->kill();
            stream->waitForFinished(3000);
        }
}

void CpuMonitor::read()
{
    buffer += QString::fromUtf8(stream->readAll());
    const QStringList rounds = parsers::takeFrames(buffer, CpuStats::marker());
    for (const QString &round : rounds)
        {
            applyRound(round, Timestamp::now());
        }
}

void CpuMonitor::applyRound(const QString &text, const QString &time)
{
    const CpuStats::Round round = CpuStats::parseRound(text);
    if (round.times.isEmpty())
        {
            return;
        }
    const QList<CpuStats::Load> loads = CpuStats::load(previous, round.times);
    const bool first = previous.isEmpty();
    previous = round.times;

    const QString newHeaders = CpuStats::csvHeaders(round.cores, round.thermal);
    if (newHeaders != headers)
        {
            headers = newHeaders;
            emit layoutChanged(CpuStats::chartRules(round.cores, round.thermal));
        }

    QHash<QString, CpuStats::Load> byName;
    for (const CpuStats::Load &load : loads)
        {
            byName.insert(load.name, load);
        }
    //"All", then every core: the rows stay, their cells change
    const int rows = 1 + int(round.cores.size());
    if (cores_model->rowCount() != rows)
        {
            cores_model->setRowCount(0);
        }
    const auto setRow = [this](int row, const QString &name, const QString &online, const CpuStats::Load &load,
                               const CpuStats::Core *core)
    {
        QList<QStandardItem *> items{new QStandardItem(name), new QStandardItem(online), numberItem(load.total), numberItem(load.user),
                                     numberItem(load.system), numberItem(load.iowait),
                                     numberItem(core && core->online && core->curKHz > 0 ? core->curKHz / 1000.0 : -1, 0),
                                     numberItem(core && core->minKHz > 0 ? core->minKHz / 1000.0 : -1, 0),
                                     numberItem(core && core->maxKHz > 0 ? core->maxKHz / 1000.0 : -1, 0),
                                     new QStandardItem(core ? core->governor : QString())};
        if (row >= cores_model->rowCount())
            {
                cores_model->appendRow(items);
                return;
            }
        for (int column = 0; column < items.size(); ++column)
            {
                QStandardItem *item = cores_model->item(row, column);
                if (!item || item->data(Qt::DisplayRole) != items[column]->data(Qt::DisplayRole))
                    {
                        cores_model->setItem(row, column, items[column]);
                    }
                else
                    {
                        delete items[column];
                    }
            }
    };
    int online = 0;
    for (const CpuStats::Core &core : round.cores)
        {
            online += core.online ? 1 : 0;
        }
    setRow(0, tr("All"), round.cores.isEmpty() ? QString() : QString("%1/%2").arg(online).arg(round.cores.size()), byName.value("cpu"), nullptr);
    for (int i = 0; i < round.cores.size(); ++i)
        {
            const CpuStats::Core &core = round.cores[i];
            const QString name = QString("cpu%1").arg(core.index);
            setRow(i + 1, name, core.online ? tr("yes") : tr("no"), core.online ? byName.value(name) : CpuStats::Load{}, &core);
        }

    thermal_model->setRowCount(0);
    for (const CpuStats::Thermal &sensor : round.thermal)
        {
            thermal_model->appendRow({new QStandardItem(sensor.sensor), numberItem(sensor.celsius)});
        }

    if (!first)
        {
            const QString line = CpuStats::csvLine(time, loads, round.cores, round.thermal);
            if (logEnabled)
                {
                    StatsCsv::write(sessionFolder, "cpu", line, headers);
                }
            emit newData(headers, line);
        }
    emit updated();
}
