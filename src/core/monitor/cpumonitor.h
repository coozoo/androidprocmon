/* Author: Yuriy Kuzin
 * CPU monitor: one adb shell reading /proc/stat, the cores' frequencies and the temperatures every few seconds;
 * load per core into the model, a csv log and newData for the charts.
 */
#ifndef CPUMONITOR_H
#define CPUMONITOR_H

#include <QObject>
#include <QProcess>
#include <QStandardItemModel>
#include "adbclient.h"
#include "apppaths.h"
#include "cpustats.h"
#include "devicesession.h"

class CpuMonitor : public QObject
{
    Q_OBJECT
public:
    CpuMonitor(AdbClient *adbClient, const DeviceSession *deviceSession, QObject *parent = nullptr);
    ~CpuMonitor();

    //a row per core ("All" first): Core, Online, Load %, User %, System %, IO wait %, MHz, Min MHz, Max MHz, Governor
    QStandardItemModel *model() const { return cores_model; }
    //a row per readable sensor: Sensor, °C
    QStandardItemModel *thermalModel() const { return thermal_model; }
    bool isRunning() const { return stream->state() != QProcess::NotRunning; }

    void start(int seconds);
    void stop();

    void setSessionFolder(const QString &folder) { sessionFolder = folder; }
    QString logFolder() const { return AppPaths::sessionDir(sessionFolder); }
    void setLogEnabled(bool enabled) { logEnabled = enabled; }

    //one round of the device's output (without the marker): the model, the csv and newData
    //(the first round only gives the cores: load needs two readings)
    void applyRound(const QString &text, const QString &time);

signals:
    void started();
    //why: empty when stopped by stop()
    void stopped(const QString &why);
    //the cores or sensors are other than before (another device): chartRules for the charts
    void layoutChanged(const QString &chartRules);
    void newData(QString headersList, QString dataList);
    void updated();

private:
    void read();

    AdbClient *adb;
    const DeviceSession *session;
    QProcess *stream;
    QString buffer;
    bool stopping = false;
    //stopped to be started again: no stopped() for it
    bool restarting = false;
    QStandardItemModel *cores_model;
    QStandardItemModel *thermal_model;
    QList<CpuStats::Times> previous;
    QString headers;
    QString sessionFolder;
    bool logEnabled = true;
};

#endif // CPUMONITOR_H
