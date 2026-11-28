/* Author: Yuriy Kuzin
 */
#include "processlist.h"

#include <QTextStream>
#include "parsers.h"

ProcessList::ProcessList(AdbClient *adbClient, const DeviceSession *deviceSession, QObject *parent)
    : QObject(parent), adb(adbClient), session(deviceSession)
{
    processList_model = new QStandardItemModel(0, 0, this);
}

/* Function to get process list by executing top command
 * maybe you will find this parsing dumb (so you'll be right)
 * yes confirmed it's dumb
 * but in order to handle old and new devices it will be dumber
 */
void ProcessList::refresh()
{
    clear();
    QTextStream cout(stdout);
    //run top one time with delay one second
    QString command = "-s " + session->serial + " shell " + session->topCommand + " -n 1 -d 1";
    cout << "topversion:" << session->topVersion << ";" << Qt::endl;
    if (session->topVersion.toLower().contains("toybox"))
        {
            command += " -b -o Pid,User,PR,NI,VIRT,RES,SHR,S,%CPU,%MEM,pcy,Name";
        }
    else if (session->topVersion.toLower().contains("busybox"))
        {
            command += " -b";
        }
    cout << command << Qt::endl;
    QString result;
    result = adb->execute(command);
    parsers::parseTopProcessList(result, session->topVersion, session->policyList, processList_model);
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
