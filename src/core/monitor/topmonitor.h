/* Author: Yuriy Kuzin
 * Top monitor: top running with a delay on the device, the lines of one or several processes (and total
 * CPU) into the model, a csv log per process and newData for the charts (of one process: chartProcess).
 */
#ifndef TOPMONITOR_H
#define TOPMONITOR_H

#include <QHash>
#include <QObject>
#include <QSet>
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
    //also while the headers are read, before top runs
    bool isRunning() const { return starting || processTopStatExec->processId() != 0; }

    //starts when not running and filter isn't empty; return: started
    //(the headers are read without blocking, top starts after them: started() then)
    //filter - process name (end of the line), several separated by commas; interval - top delay in seconds as text
    bool start(const QString &filterText, const QString &intervalText);
    void stop();
    void clearModel();

    //folder of the csv logs of this run of the program
    void setSessionFolder(const QString &folder) { sessionFolder = folder; }
    //where the csv logs go
    QString logFolder() const { return AppPaths::sessionDir(sessionFolder); }
    void setLogEnabled(bool enabled) { logEnabled = enabled; }
    //the charts get CPU of the whole device as 100% (toybox counts each core as 100%); the csv keeps top's values
    void setNormalised(bool normalised) { normalise = normalised; }
    bool isNormalised() const { return normalise; }

    //toybox 0.7 repeats its first frame forever in batch mode: top runs once per round instead
    static bool needsRoundLoop(const QString &topVersion);
    //the command of the running top on the device
    static QString streamCommand(const QString &topCommand, const QString &topVersion, const QString &filter, const QString &interval);
    //the end of every round of the round loop
    static QString roundMarker() { return "__APM_TOP__"; }
    //output of top (a chunk, or a whole round of the loop): the thread counts it carries taken out, a row parsed
    //return: the row added, -1 when none
    int applyChunk(const QString &text, const QString &dt);
    //the table's columns from top's header line and its total cpu line (what start() reads first)
    void setHeaders(const QString &header, const QString &totalCpu);
    //what the parser may ask adb: the thread count or RSS of a numeric PID, nothing else
    static bool isKnownQuestion(const QString &command);
    //thread counts (RSS) asked of adb and not answered yet
    bool hasPendingQuestions() const { return !asked.isEmpty(); }
    //the processes the rows are of (start() sets it)
    void setFilter(const QString &filterText);
    //"a, b,,a " -> a, b: the processes of a filter text, each once
    static QStringList processNames(const QString &filterText);
    QStringList processes() const { return names; }
    //the process whose rows go to the charts (the first one when not set; one process: all rows)
    void setChartProcess(const QString &name) { chartName = name; }
    QString chartProcess() const { return chartName; }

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
    //the headers read: top starts
    void startStream(const QString &header, const QString &totalCpu, const QString &intervalText);
    //a row of the model (just parsed) to the csv log and the charts
    void rowParsed(int row, const QString &process);
    //the lines of one process of several (and the lines of none of them: total CPU), for the parser
    QString linesOf(const QString &text, const QString &process) const;
    //what the parser asks adb (thread count, RSS of the row's pid): from the stream or from the last answer,
    //never waited for (an answer not there yet is asked for, the next row gets it)
    QString cachedAnswer(const QString &command);

private:
    AdbClient *adb;
    const DeviceSession *session;
    QProcess *processTopStatExec;
    QStandardItemModel *processTopStat_model;
    QString filter;
    QStringList names;
    QString chartName;
    QString sessionFolder;
    bool logEnabled = true;
    bool normalise = false;
    bool starting = false;
    //a start asked again while the headers were read: the old answers are dropped
    int startNumber = 0;
    QString streamBuffer;
    QHash<QString, QString> answers;
    QSet<QString> asked;

    //some kind of global buffer which updated from processTopStatUpdateText
    //don't forget to reset it after/before using (actually stopping/starting top process monitor)
    int totalCPUcolumnCounter = 0;
    QString totalCPUBuffer = "";
};

#endif // TOPMONITOR_H
