/* Author: Yuriy Kuzin
 * Top monitor: top running with a delay on the device, the lines of one process (and total CPU)
 * into the model, a csv log and newData for the charts.
 */
#ifndef TOPMONITOR_H
#define TOPMONITOR_H

#include <QObject>
#include <QProcess>
#include <QStandardItemModel>
#include "adbclient.h"
#include "devicesession.h"
#include "apppaths.h"

class TopMonitor : public QObject
{
    Q_OBJECT
public:
    TopMonitor(AdbClient *adbClient, const DeviceSession *deviceSession, QObject *parent = nullptr);
    ~TopMonitor();

    QStandardItemModel *model() const { return processTopStat_model; }
    bool isRunning() const { return processTopStatExec->processId() != 0; }

    //starts when not running and filter isn't empty; return: started
    //filter - process name (end of the line), interval - top delay in seconds as text
    bool start(const QString &filterText, const QString &intervalText);
    void stop();
    void clearModel();

    //folder of the csv logs of this run of the program
    void setSessionFolder(const QString &folder) { sessionFolder = folder; }
    //where the csv logs go
    QString logFolder() const { return AppPaths::sessionDir(sessionFolder); }
    void setLogEnabled(bool enabled) { logEnabled = enabled; }

signals:
    void headersReady();
    void started();
    void stopped(int reason);
    //every new row: csv header and data line (both empty when logging is off)
    void newData(QString headersList, QString dataList);
    void rowAdded();

private slots:
    void processTopStatUpdateText();

private:
    AdbClient *adb;
    const DeviceSession *session;
    QProcess *processTopStatExec;
    QStandardItemModel *processTopStat_model;
    QString filter;
    QString sessionFolder;
    bool logEnabled = true;

    //some kind of global buffer which updated from processTopStatUpdateText
    //don't forget to reset it after/before using (actually stopping/starting top process monitor)
    int totalCPUcolumnCounter = 0;
    QString totalCPUBuffer = "";
};

#endif // TOPMONITOR_H
