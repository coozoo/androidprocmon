/* Author: Yuriy Kuzin
 */
#include "topmonitor.h"

#include <QDateTime>
#include <QTextStream>
#include "parsers.h"
#include "timestamp.h"
#include "statscsv.h"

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
    //the process is killed with this object, nobody is listening anymore
    processTopStatExec->disconnect(this);
}

/* function that launching top process with delay
 * yes I know there is code dublication...
 */
bool TopMonitor::start(const QString &filterText, const QString &intervalText)
{

    totalCPUcolumnCounter = 0;
    totalCPUBuffer = "";
    if (processTopStatExec->processId() == 0)
        {
            if (filterText != "")
                {
                    filter = filterText;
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
                    QTextStream cout(stdout);
                    cout << "headercommand: " << headercommand << Qt::endl;
                    QString result;
                    result = adb->execute(headercommand);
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
                    cout << "totalcpucommand: " << totalcpucommand << Qt::endl;
                    // remove all multiple spaces
                    QString resulttotalcpu;
                    resulttotalcpu = adb->execute(totalcpucommand);
                    totalCPUcolumnCounter = parsers::buildTopMonitorHeaders(result, resulttotalcpu, session->topVersion, processTopStat_model);
                    emit headersReady();
                    //actually here is the start top with delay parameter
                    //tried a lot of devices looks like this way should work
                    //to get system and process data
                    QString command = session->topCommand + " -d " + intervalText;
                    if (session->topVersion.toLower().contains("toybox"))
                        {
                            command += " -b -o Pid,User,PR,NI,VIRT,RES,SHR,S,%CPU,%MEM,pcy,Name ";
                            command += " |grep -v grep| grep --line-buffered -E '" + filter + "$|user.*sys'| cat";
                        }
                    else if (session->topVersion.toLower().contains("busybox"))
                        {
                            command += " -b";
                            command += " |grep -v grep| grep --line-buffered -E '" + filter + "$|usr.*sys'| cat";
                        }
                    cout << command << Qt::endl;
                    QStringList adbArgs;
                    adbArgs << "-s" << session->serial << "shell" << command;

                    processTopStatExec->start(adb->binary(), adbArgs);
                    emit started();
                    return true;
                }
        }
    return false;
}

void TopMonitor::stop()
{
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
    QTextStream cout(stdout);
    //timestamp date
    //the parser splits top's line at spaces and turns the first column's '_' back into one
    QString dt = Timestamp::now().replace(' ', '_');
    QString appendText(processTopStatExec->readAll());
    int rowj = parsers::parseTopMonitorChunk(appendText, dt, session->topVersion, filter, session->serial,
                                            session->policyList, totalCPUcolumnCounter, totalCPUBuffer, processTopStat_model,
                                            [this](const QString &command) { return adb->execute(command); });
    if (rowj >= 0)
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
                    QTextStream cout(stdout);
                    cout << headersList << Qt::endl << logLine << Qt::endl;
                    StatsCsv::write(sessionFolder, namecur + "_" + pidcur + "_top", logLine, headersList);
                }
            emit newData(headersList, logLine);
            emit rowAdded();
        }
}
