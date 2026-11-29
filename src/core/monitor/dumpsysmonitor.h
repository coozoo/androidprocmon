/* Author: Yuriy Kuzin
 * Dumpsys monitor: dumpsys meminfo of one app on a timer, every sample a row of the model,
 * a csv log and newData for the charts.
 */
#ifndef DUMPSYSMONITOR_H
#define DUMPSYSMONITOR_H

#include <QObject>
#include <QStandardItemModel>
#include <QTimer>
#include "adbclient.h"
#include "devicesession.h"
#include "apppaths.h"

class DumpsysMonitor : public QObject
{
    Q_OBJECT
public:
    DumpsysMonitor(AdbClient *adbClient, const DeviceSession *deviceSession, QObject *parent = nullptr);

    QStandardItemModel *model() const { return processDumpsysStat_model; }
    bool isRunning() const { return dumpsysProcTimer.isActive(); }

    //stops when running, starts when not; nothing when the app name is empty
    void startStop(const QString &appName, int intervalSeconds);
    void clearModel();

    //folder of the csv logs of this run of the program
    void setSessionFolder(const QString &folder) { sessionFolder = folder; }
    //where the csv logs go
    QString logFolder() const { return AppPaths::sessionDir(sessionFolder); }
    void setLogEnabled(bool enabled) { logEnabled = enabled; }

signals:
    void started();
    void stopped();
    //every new row: csv header and data line (both empty when logging is off)
    void newData(QString headersList, QString dataList);
    void rowAdded();

private slots:
    void on_dumpsysProcTimer();

private:
    AdbClient *adb;
    const DeviceSession *session;
    QTimer dumpsysProcTimer;
    QStandardItemModel *processDumpsysStat_model;
    QString filter;
    QString sessionFolder;
    QString processDumpsysAndroidVersion = "";
    bool logEnabled = true;
    //a dumpsys is running
    bool waiting = false;
    //one dumpsys output into the model, the csv and newData
    void addResult(const QString &result, const QString &dt);
};

#endif // DUMPSYSMONITOR_H
