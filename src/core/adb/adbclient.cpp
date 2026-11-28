/* Author: Yuriy Kuzin
 * Runs adb: finds the binary, executes short commands and waits for their output.
 */
#include "adbclient.h"

#include <QCoreApplication>
#include <QDebug>
#include <QFile>
#include <QProcess>
#include <QSettings>
#include <QTextStream>

AdbClient::AdbClient(QObject *parent) : QObject(parent)
{
}

void AdbClient::setBinary(const QString &binary)
{
    adbBinary = binary;
}

QString AdbClient::binary() const
{
    return adbBinary;
}

/* function useful to execute small adb commands in short time
 * execute any adb command and wait for result to return it
 * (maybe it's the reason of small glitching during dumpsys I will try to replace it later)
 */
QString AdbClient::execute(QString adbCommand) const
{
    QString result;
    QProcess adbexec;
    adbexec.setProcessChannelMode(QProcess::MergedChannels);
    //adbexec.start(adbBinary + " " + adbCommand);
    adbexec.start(adbBinary, adbCommand.split(' '));
    qDebug()<<"executeADBCommand: "<<adbBinary<<adbCommand.split(' ');
    if (adbexec.waitForStarted())
        {
            adbexec.waitForFinished();
            result = adbexec.readAllStandardOutput();
            if (result == "")
                {result = adbexec.readAll();}
        }
 else {
    qDebug() << "ADB process failed to start:" << adbexec.errorString();
}
    adbexec.close();
    return result;

// Found in one of forums. I like this implementation of exec but need to test what is better somewhen
//    QString result;
//    QEventLoop looper;
//    QProcess *p = new QProcess(&looper);
//    p->setProcessChannelMode(QProcess::MergedChannels);
//    QObject::connect(p,static_cast<void(QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished),&looper,&QEventLoop::quit);
//    QObject::connect(p,&QProcess::errorOccurred,[&result]()->void{qDebug("Error in Process"); result.clear();});
//    QObject::connect(p,&QProcess::errorOccurred,&looper,&QEventLoop::quit);
//    QObject::connect(p,&QProcess::readyReadStandardOutput,[p,&result]()->void{result+=p->readAllStandardOutput();});
//    const QString c = QString(adbBinary + " " + adbCommand);
//    p->start(c);
//    looper.exec();
//    p->deleteLater();
//    return result;
}

/* I know it's little bit stupid but it does what I want
 * the first item appended to list is prefarable to launch
 */
QString AdbClient::locate()
{
    QString returnpath = "";
    QTextStream cout(stdout);
    cout << "Choosing ADB path" << Qt::endl;
    QSettings s;
    if (s.contains("adbPath"))
        {
            returnpath = s.value("adbPath").toString();
            cout << "adb overided by settings: " << returnpath << Qt::endl;
            return returnpath;
        }
    QStringList adbPath = QStringList();
#ifdef Q_OS_MAC
    adbPath.append(qApp->applicationDirPath() + "/androidprocmon.app/Contents/MacOS/adb");
    adbPath.append(qApp->applicationDirPath() + "/adb");
    adbPath.append("./adb");
    adbPath.append("~/Library/Android/sdk/platform-tools/adb");
    adbPath.append("adb");
    foreach (const QString &path, adbPath)
        {
            if (QFile(path).exists())
                {
                    returnpath = path;
                    break;
                }
        }
#endif
#ifdef Q_OS_WIN
    adbPath.append(qApp->applicationDirPath() + "/adb.exe");
    adbPath.append("/adb.exe");
    foreach (const QString &path, adbPath)
        {
            if (QFile(path).exists())
                {
                    returnpath = path;
                    break;
                }
        }

#endif
#ifdef Q_OS_LINUX
    adbPath.append("./adb");
    adbPath.append(qApp->applicationDirPath() + "/adb");
    adbPath.append("/usr/bin/adb");
    adbPath.append("adb");
    foreach (const QString &path, adbPath)
        {
            if (QFile(path).exists())
                {
                    returnpath = path;
                    break;
                }
        }
#endif
    cout << "adb found: " << returnpath << Qt::endl;
    return returnpath;
}
