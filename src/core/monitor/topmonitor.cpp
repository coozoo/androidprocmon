/* Author: Yuriy Kuzin
 */
#include "topmonitor.h"
#include "apmlog.h"

#include <QDateTime>
#include <algorithm>
#include "parsers.h"
#include "timestamp.h"
#include "statscsv.h"
#include "cpustats.h"
#include "rowcap.h"
#include "shellquote.h"
#include <QRegularExpression>

TopMonitor::TopMonitor(AdbClient *adbClient, const DeviceSession *deviceSession, QObject *parent)
    : QObject(parent), adb(adbClient), session(deviceSession)
{
    processTopStat_model = new QStandardItemModel(0, 0, this);
    processTopStatExec = new QProcess(this);
    //read top output
    connect(processTopStatExec, &QProcess::readyReadStandardOutput, this, &TopMonitor::processTopStatUpdateText);
    //if top closed
    connect(processTopStatExec, &QProcess::finished, this, [this](int reason) { emit stopped(reason); });
}

TopMonitor::~TopMonitor()
{
    //nobody is listening anymore: the process is stopped here, not left to be killed with this object
    processTopStatExec->disconnect(this);
    processTopStatExec->kill();
    processTopStatExec->waitForFinished(2000);
}

bool TopMonitor::needsRoundLoop(const QString &topVersion)
{
    return topVersion.toLower().contains("toybox") && topVersion.contains("0.7.");
}

QStringList TopMonitor::processNames(const QString &filterText)
{
    QStringList list;
    for (const QString &part : filterText.split(',', Qt::SkipEmptyParts))
        {
            const QString name = part.trimmed();
            if (!name.isEmpty() && !list.contains(name))
                {
                    list << name;
                }
        }
    return list;
}

void TopMonitor::setFilter(const QString &filterText)
{
    names = processNames(filterText);
    //one process: the name as it was typed (the parser and the command as they always were)
    filter = names.size() > 1 ? filterText : names.value(0);
    if (!names.contains(chartName))
        {
            chartName = names.value(0);
        }
}

QString TopMonitor::streamCommand(const QString &topCommand, const QString &topVersion, const QString &filter, const QString &interval)
{
    //the name as it is (the parser matches it as text), one word for sh: it can come from the device;
    //several: any of them
    const QStringList list = processNames(filter);
    QStringList escaped;
    for (const QString &one : list)
        {
            escaped << Shell::escapeEre(one);
        }
    const QString name = list.size() > 1 ? "(" + escaped.join('|') + ")" : Shell::escapeEre(list.value(0, filter));
    //actually here is the start top with delay parameter
    //tried a lot of devices looks like this way should work
    //to get system and process data
    QString command = topCommand + " -d " + interval;
    if (needsRoundLoop(topVersion))
        {
            //one frame a round (it is measured over a moment, then the pause), the thread count of the rows with it
            const QString fields = " -b -o Pid,User,PR,NI,VIRT,RES,SHR,S,%CPU,%MEM,pcy,Name";
            command = "while true; do o=$(" + topCommand + " -n 1 -d 1" + fields + " |grep -v grep| grep -E " + Shell::quote(name + "$|user.*sys") + "); "
                      "echo \"$o\"; echo \"$o\" | grep -E " + Shell::quote(name + "$") + " | while read p r; do "
                      "echo \"__APM_THR__ $p $(ls /proc/$p/task 2>/dev/null | wc -l)\"; done; "
                      "echo " + roundMarker() + "; sleep " + interval + "; done";
        }
    else if (topVersion.toLower().contains("toybox"))
        {
            command += " -b -o Pid,User,PR,NI,VIRT,RES,SHR,S,%CPU,%MEM,pcy,Name ";
            command += " |grep -v grep| grep --line-buffered -E " + Shell::quote(name + "$|user.*sys") + "| cat";
        }
    else if (topVersion.toLower().contains("busybox"))
        {
            command += " -b";
            command += " |grep -v grep| grep --line-buffered -E " + Shell::quote(name + "$|usr.*sys") + "| cat";
        }
    return command;
}

/* function that launching top process with delay
 * the header and the total cpu line are read first (without waiting for them), then top starts
 */
bool TopMonitor::start(const QString &filterText, const QString &intervalText)
{

    totalCPUcolumnCounter = 0;
    totalCPUBuffer = "";
    if (processTopStatExec->processId() == 0 && !starting)
        {
            if (!processNames(filterText).isEmpty())
                {
                    setFilter(filterText);
                    starting = true;
                    const int number = ++startNumber;
                    streamBuffer.clear();
                    answers.clear();
                    asked.clear();
                    //get headers
                    QString headercommand = "-s " + session->serial + " shell " + session->topCommand + " -n 1 -d 1";
                    if (session->topVersion.toLower().contains("toybox"))
                        {
                            headercommand += " -b -o Pid,User,PR,NI,VIRT,RES,SHR,S,%CPU,%MEM,pcy,Name|grep -v grep";
                        }
                    else if (session->topVersion.toLower().contains("busybox"))
                        {
                            headercommand += " -b |grep -v grep";
                        }
                    headercommand += "|grep -i pid|grep -i cpu";
                    qCInfo(lcAdb).noquote() << "headercommand:" << headercommand;
                    //get system data and "headers" actually all of this in one row
                    QString totalcpucommand = "-s " + session->serial + " shell " + session->topCommand + " -n 1 -d 1";
                    if (session->topVersion.toLower().contains("toybox"))
                        {
                            totalcpucommand += " -b -o Pid,User,PR,NI,VIRT,RES,SHR,S,%CPU,%MEM,pcy,Name";
                            totalcpucommand += "|grep -v grep|grep user|grep sys";
                        }
                    else if (session->topVersion.toLower().contains("busybox"))
                        {
                            totalcpucommand += " -b";
                            totalcpucommand += "|grep -v grep|grep usr|grep sys";
                        }
                    else
                        {
                            totalcpucommand += "|grep User|grep System";
                        }
                    qCInfo(lcAdb).noquote() << "totalcpucommand:" << totalcpucommand;
                    adb->executeAsync(headercommand, this, [this, number, totalcpucommand, intervalText](const QString &result)
                    {
                        if (number != startNumber || !starting)
                            {
                                return;
                            }
                        adb->executeAsync(totalcpucommand, this, [this, number, result, intervalText](const QString &resulttotalcpu)
                        {
                            if (number != startNumber || !starting)
                                {
                                    return;
                                }
                            startStream(result, resulttotalcpu, intervalText);
                        });
                    });
                    return true;
                }
        }
    return false;
}

void TopMonitor::setHeaders(const QString &header, const QString &totalCpu)
{
    totalCPUcolumnCounter = parsers::buildTopMonitorHeaders(header, totalCpu, session->topVersion, processTopStat_model);
    totalCPUBuffer = "";
    emit headersReady();
}

void TopMonitor::startStream(const QString &header, const QString &totalCpu, const QString &intervalText)
{
    starting = false;
    setHeaders(header, totalCpu);
    const QString command = streamCommand(session->topCommand, session->topVersion, filter, intervalText);
    qCInfo(lcAdb).noquote() << command;
    QStringList adbArgs;
    adbArgs << "-s" << session->serial << "shell" << command;
    processTopStatExec->start(adb->binary(), adbArgs);
    emit started();
}

void TopMonitor::stop()
{
    if (starting)
        {
            //the headers are still read: top never starts
            starting = false;
            emit stopped(0);
            return;
        }
    processTopStatExec->close();
}

void TopMonitor::clearModel()
{
    processTopStat_model->setRowCount(0);
    processTopStat_model->setColumnCount(0);
}

//slot to handle when new data from top process received
void TopMonitor::processTopStatUpdateText()
{
    //timestamp date
    //the parser splits top's line at spaces and turns the first column's '_' back into one
    const QString dt = Timestamp::now().replace(' ', '_');
    const QString appendText(processTopStatExec->readAll());
    if (!needsRoundLoop(session->topVersion))
        {
            applyChunk(appendText, dt);
            return;
        }
    //the round loop: whole rounds only
    streamBuffer += appendText;
    for (const QString &round : parsers::takeFrames(streamBuffer, roundMarker()))
        {
            applyChunk(round, dt);
        }
}

int TopMonitor::applyChunk(const QString &text, const QString &dt)
{
    //"__APM_THR__ <pid> <threads>" of the round loop: what the parser would ask adb
    QString appendText;
    for (const QString &line : text.split('\n'))
        {
            if (line.startsWith("__APM_THR__ "))
                {
                    const QStringList parts = line.simplified().split(' ');
                    if (parts.size() == 3)
                        {
                            answers.insert("-s " + session->serial + " shell ls /proc/" + parts[1] + "/task|wc -l", parts[2]);
                        }
                    continue;
                }
            appendText += line + "\n";
        }
    if (!text.endsWith('\n'))
        {
            appendText.chop(1);
        }
    if (names.size() <= 1)
        {
            const int rowj = parsers::parseTopMonitorChunk(appendText, dt, session->topVersion, filter, session->serial,
                                                           session->policyList, totalCPUcolumnCounter, totalCPUBuffer, processTopStat_model,
                                                           [this](const QString &command) { return cachedAnswer(command); });
            if (rowj >= 0)
                {
                    rowParsed(rowj, filter);
                }
            return rowj;
        }
    //several: the parser takes one process's line of a chunk, it is given each process's lines in turn
    int last = -1;
    for (const QString &process : std::as_const(names))
        {
            const int rowj = parsers::parseTopMonitorChunk(linesOf(appendText, process), dt, session->topVersion, process, session->serial,
                                                           session->policyList, totalCPUcolumnCounter, totalCPUBuffer, processTopStat_model,
                                                           [this](const QString &command) { return cachedAnswer(command); });
            if (rowj >= 0)
                {
                    rowParsed(rowj, process);
                    last = rowj;
                }
        }
    return last;
}

QString TopMonitor::linesOf(const QString &text, const QString &process) const
{
    QStringList kept;
    for (const QString &line : text.split('\n'))
        {
            QString end = line;
            while (end.endsWith('\r') || end.endsWith(' '))
                {
                    end.chop(1);
                }
            bool other = false;
            for (const QString &name : names)
                {
                    if (name != process && end.endsWith(name) && !end.endsWith(process))
                        {
                            other = true;
                            break;
                        }
                }
            if (!other)
                {
                    kept << line;
                }
        }
    return kept.join('\n');
}

void TopMonitor::rowParsed(int rowj, const QString &process)
{
    //write top process stat into file
    QString headersList = "";
    QString logLine = "";
    QString pidcur = "";
    QString namecur = "";
    //the charts get the row whether it is logged or not ("Log" is about the csv file)
    parsers::modelRowToCsv(processTopStat_model, rowj, headersList, logLine, pidcur, namecur);
    if (logEnabled)
        {
            qCDebug(lcMonitor).noquote() << headersList;
            qCDebug(lcMonitor).noquote() << logLine;
            StatsCsv::write(sessionFolder, namecur + "_" + pidcur + "_top", logLine, headersList);
        }
    //an empty cell (the thread count not there yet) is unknown to the charts, not 0
    QStringList cells = logLine.split(',');
    std::replace(cells.begin(), cells.end(), QString(), QString("-1"));
    QString chartLine = cells.join(',');
    if (normalise)
        {
            CpuStats::normaliseTopRow(headersList, chartLine);
        }
    //several processes: the charts follow one of them (their curves would jump between processes)
    if (names.size() <= 1 || process == chartName)
        {
            emit newData(headersList, chartLine);
        }
    RowCap::trimOldest(processTopStat_model);
    emit rowAdded();
}

bool TopMonitor::isKnownQuestion(const QString &command)
{
    //the PID is a cell of the parsed row (device output): nothing but the two known commands, for a number
    static const QRegularExpression known("^-s \\S+ shell (ls /proc/\\d+/task\\|wc -l|cat /proc/\\d+/status\\|grep RSS\\|grep -Eo '\\[0-9\\]\\{1,50\\}')$");
    return known.match(command).hasMatch();
}

QString TopMonitor::cachedAnswer(const QString &command)
{
    const auto found = answers.constFind(command);
    const QString cached = found != answers.constEnd() ? *found : QString();
    //the round loop brings the thread count with every round; streaming top: asked again for the next row
    const bool fromStream = found != answers.constEnd() && needsRoundLoop(session->topVersion);
    if (!isKnownQuestion(command))
        {
            return cached;
        }
    if (!fromStream && !asked.contains(command))
        {
            asked.insert(command);
            const int number = startNumber;
            adb->executeAsync(command, this, [this, command, number](const QString &output)
            {
                asked.remove(command);
                if (number == startNumber)
                    {
                        answers.insert(command, output.trimmed());
                    }
            });
        }
    return cached;
}
