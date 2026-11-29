/* Author: Yuriy Kuzin
 */
#include "processlist.h"

#include <QHash>
#include <QTextStream>
#include "parsers.h"

ProcessList::ProcessList(AdbClient *adbClient, const DeviceSession *deviceSession, QObject *parent)
    : QObject(parent), adb(adbClient), session(deviceSession)
{
    processList_model = new QStandardItemModel(0, 0, this);
    stream = new AdbStream(this);
    connect(stream, &AdbStream::frame, this, [this](const QString &frame)
    {
        if (!applyFrame(frame) && !frame.trimmed().isEmpty())
            {
                //no processes in it: top's own complaint, say it and stop
                const QString why = frame.trimmed().split('\n').first().trimmed();
                stopStreaming();
                emit streamStopped(why);
            }
    });
    connect(stream, &AdbStream::stopped, this, [this](const QString &why)
    {
        //empty: stopped here
        if (!why.isEmpty())
            {
                emit streamStopped(why.split('\n').first().trimmed());
            }
    });
}

ProcessList::~ProcessList() = default;

QString ProcessList::topOnce() const
{
    //run top one time with delay one second
    QString command = session->topCommand + " -n 1 -d 1";
    if (session->topVersion.toLower().contains("toybox"))
        {
            command += " -b -o Pid,User,PR,NI,VIRT,RES,SHR,S,%CPU,%MEM,pcy,Name";
        }
    else if (session->topVersion.toLower().contains("busybox"))
        {
            command += " -b";
        }
    return command;
}

/* Function to get process list by executing top command
 * maybe you will find this parsing dumb (so you'll be right)
 * yes confirmed it's dumb
 * but in order to handle old and new devices it will be dumber
 */
void ProcessList::refresh()
{
    QTextStream cout(stdout);
    QString command = "-s " + session->serial + " shell " + topOnce();
    cout << "topversion:" << session->topVersion << ";" << Qt::endl;
    cout << command << Qt::endl;
    //top takes a second or more: without blocking the window
    if (refreshing)
        {
            return;
        }
    refreshing = true;
    adb->executeAsync(command, this, [this](const QString &result)
    {
        refreshing = false;
        applyFrame(result);
    });
}

QString ProcessList::streamCommand(int seconds) const
{
    return "while true; do " + topOnce() + "; echo " + frameMarker() + "; sleep " + QString::number(qMax(1, seconds)) + "; done";
}

void ProcessList::startStreaming(int seconds)
{
    stream->start(adb->binary(), {"-s", session->serial, "shell", streamCommand(seconds)}, frameMarker(), AdbStream::Channels::Separate);
}

void ProcessList::stopStreaming()
{
    stream->stop();
}

bool ProcessList::applyFrame(const QString &text)
{
    QStandardItemModel fresh;
    parsers::parseTopProcessList(text, session->topVersion, session->policyList, &fresh);
    if (fresh.columnCount() == 0)
        {
            return false;
        }
    emit updated(merge(processList_model, fresh));
    return true;
}

bool ProcessList::merge(QStandardItemModel *model, const QStandardItemModel &fresh)
{
    bool sameColumns = model->columnCount() == fresh.columnCount() && model->columnCount() > 0;
    for (int column = 0; sameColumns && column < fresh.columnCount(); ++column)
        {
            sameColumns = model->headerData(column, Qt::Horizontal) == fresh.headerData(column, Qt::Horizontal);
        }
    const int pidColumn = parsers::headerIdByName(&fresh, "pid");
    const auto copyRow = [&fresh](int row)
    {
        QList<QStandardItem *> items;
        for (int column = 0; column < fresh.columnCount(); ++column)
            {
                const QStandardItem *item = fresh.item(row, column);
                items << (item ? item->clone() : new QStandardItem());
            }
        return items;
    };
    if (!sameColumns || pidColumn < 0)
        {
            model->setRowCount(0);
            model->setColumnCount(0);
            for (int column = 0; column < fresh.columnCount(); ++column)
                {
                    const QStandardItem *header = fresh.horizontalHeaderItem(column);
                    model->setHorizontalHeaderItem(column, header ? header->clone() : new QStandardItem());
                }
            for (int row = 0; row < fresh.rowCount(); ++row)
                {
                    model->appendRow(copyRow(row));
                }
            return true;
        }

    QHash<QString, int> freshRows;
    for (int row = 0; row < fresh.rowCount(); ++row)
        {
            freshRows.insert(fresh.index(row, pidColumn).data().toString(), row);
        }
    //ended processes (from the bottom: the rows above keep their numbers)
    for (int row = model->rowCount() - 1; row >= 0; --row)
        {
            if (!freshRows.contains(model->index(row, pidColumn).data().toString()))
                {
                    model->removeRow(row);
                }
        }
    //running ones: only the cells that changed
    QHash<QString, int> rows;
    for (int row = 0; row < model->rowCount(); ++row)
        {
            const QString pid = model->index(row, pidColumn).data().toString();
            rows.insert(pid, row);
            const int from = freshRows.value(pid);
            for (int column = 0; column < fresh.columnCount(); ++column)
                {
                    const QStandardItem *source = fresh.item(from, column);
                    const QVariant value = source ? source->data(Qt::DisplayRole) : QVariant();
                    QStandardItem *item = model->item(row, column);
                    if (!item)
                        {
                            model->setItem(row, column, source ? source->clone() : new QStandardItem());
                        }
                    else if (item->data(Qt::DisplayRole) != value)
                        {
                            item->setData(value, Qt::DisplayRole);
                        }
                }
        }
    //new ones, in top's order
    for (int row = 0; row < fresh.rowCount(); ++row)
        {
            if (!rows.contains(fresh.index(row, pidColumn).data().toString()))
                {
                    model->appendRow(copyRow(row));
                }
        }
    return false;
}

/* function to clear process list table
*/
void ProcessList::clear()
{
    processList_model->setRowCount(0);
    processList_model->setColumnCount(0);
}

int ProcessList::headerIdByName(const QString &columnName) const
{
    return parsers::headerIdByName(processList_model, columnName);
}
