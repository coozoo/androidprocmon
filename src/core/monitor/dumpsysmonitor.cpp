/* Author: Yuriy Kuzin
 */
#include "dumpsysmonitor.h"
#include "apmlog.h"
#include "rowcap.h"
#include "shellquote.h"

#include <QDateTime>
#include "parsers.h"
#include "timestamp.h"
#include "statscsv.h"

DumpsysMonitor::DumpsysMonitor(AdbClient *adbClient, const DeviceSession *deviceSession, QObject *parent)
    : QObject(parent), adb(adbClient), session(deviceSession)
{
    processDumpsysStat_model = new QStandardItemModel(0, 0, this);
    //call when timer timeout
    connect(&dumpsysProcTimer, &QTimer::timeout, this, &DumpsysMonitor::on_dumpsysProcTimer);
}

/* stop start timer and emit signals for that
 */
void DumpsysMonitor::startStop(const QString &appName, int intervalSeconds)
{
    if (appName != "")
        {
            if (dumpsysProcTimer.isActive())
                {
                    dumpsysProcTimer.stop();
                    processDumpsysAndroidVersion = "";
                    emit stopped();
                }
            else
                {
                    filter = appName;
                    processDumpsysAndroidVersion = adb->execute("-s " + session->serial + " shell getprop ro.build.version.release").trimmed();
                    qCInfo(lcAdb).noquote() << "Android Version:" << processDumpsysAndroidVersion;
                    dumpsysProcTimer.start(intervalSeconds * 1000);
                    emit started();
                }
        }
}

void DumpsysMonitor::clearModel()
{
    processDumpsysStat_model->setRowCount(0);
    processDumpsysStat_model->setColumnCount(0);
}

/* Slot connected to dumpsys timer
 * here's launched dumpsys and parse all the data to table
 */
void DumpsysMonitor::on_dumpsysProcTimer()
{
    qCDebug(lcMonitor).noquote() << "dumpsys triggered";
    //the last dumpsys still running (a slow device): this round is skipped
    if (waiting)
        {
            return;
        }
    QString dt = Timestamp::now();
    waiting = true;
    //without blocking the window: dumpsys can take seconds
    adb->executeAsync("-s " + session->serial + " shell dumpsys meminfo " + Shell::quote(filter), this, [this, dt](const QString &result)
    {
        waiting = false;
        if (dumpsysProcTimer.isActive())
            {
                addResult(result, dt);
            }
    });
}

void DumpsysMonitor::addResult(const QString &result, const QString &dt)
{
    //another stupid parsing
    parsers::DumpsysLines parsed = parsers::parseDumpsysMeminfo(result, filter, dt);
    if (parsed.valid)
        {
            const int rowsBefore = processDumpsysStat_model->rowCount();
            parsers::appendDumpsysRow(parsed.headerLine, parsed.dataLine, processDumpsysStat_model);
            //no row came of it (an output without the memory table): nothing to log or chart
            if (processDumpsysStat_model->rowCount() == rowsBefore)
                {
                    qCDebug(lcMonitor).noquote() << "dumpsys: no row from the output for" << filter;
                    return;
                }

            int rowj = processDumpsysStat_model->rowCount() - 1;
            //write dumpsys stat into file
            QString headersList = "";
            QString logLine = "";
            QString pidcur = "";
            QString namecur = "";
            //the charts get the row whether it is logged or not ("Log" is about the csv file)
            parsers::modelRowToCsv(processDumpsysStat_model, rowj, headersList, logLine, pidcur, namecur);
            if (logEnabled)
                {
                    qCDebug(lcMonitor).noquote() << headersList;
                    qCDebug(lcMonitor).noquote() << logLine;
                    //system_server's meminfo does not say its pid
                    StatsCsv::write(sessionFolder, namecur + (pidcur.isEmpty() ? QString() : "_" + pidcur) + "_dumpsys", logLine, headersList);
                }
            emit newData(headersList, logLine);
            RowCap::trimOldest(processDumpsysStat_model);
            emit rowAdded();
        }
    else
        {
            qCDebug(lcMonitor).noquote() << "No such process or incorrect output";
        }
}
