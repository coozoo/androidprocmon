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
    stream = new AdbStream(this);
    connect(stream, &AdbStream::frame, this, [this](const QString &round) { applyRound(round, Timestamp::now()); });
    connect(stream, &AdbStream::stopped, this, &CpuMonitor::stopped);
}

CpuMonitor::~CpuMonitor() = default;

void CpuMonitor::start(int seconds)
{
    previous.clear();
    stream->start(adb->binary(), {"-s", session->serial, "shell", CpuStats::streamCommand(seconds)}, CpuStats::marker());
    emit started();
}

void CpuMonitor::stop()
{
    stream->stop();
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
