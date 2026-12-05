/* Author: Yuriy Kuzin
 * Runs adb: finds the binary, executes short commands and waits for their output.
 */
#include "adbclient.h"
#include "apmlog.h"

#include <QCoreApplication>
#include <QDebug>
#include <QFile>
#include <QPointer>
#include <QProcess>
#include <QSettings>
#include <QTimer>
#include <memory>
#include <utility>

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
 * (a device that hangs is given up after timeoutMs, and said so)
 */
QString AdbClient::execute(QString adbCommand, int timeoutMs)
{
    QString result;
    QProcess adbexec;
    adbexec.setProcessChannelMode(QProcess::MergedChannels);
    adbexec.start(adbBinary, adbCommand.split(' '));
    qCDebug(lcAdb).noquote()<<"adb"<<adbCommand;
    bool failedToStart = false;
    bool timedOut = false;
    if (adbexec.waitForStarted())
        {
            if (!adbexec.waitForFinished(timeoutMs))
                {
                    timedOut = adbexec.state() != QProcess::NotRunning;
                    adbexec.kill();
                    adbexec.waitForFinished(1000);
                }
            result = adbexec.readAllStandardOutput();
            if (result == "")
                {result = adbexec.readAll();}
        }
    else
        {
            failedToStart = true;
            qCWarning(lcAdb) << "ADB process failed to start:" << adbexec.errorString();
        }
    adbexec.close();
    report(adbCommand, result, failedToStart, timedOut, timeoutMs);
    return result;
}

void AdbClient::executeAsync(const QString &adbCommand, QObject *context, std::function<void(const QString &)> done, int timeoutMs)
{
    auto *adbexec = new QProcess(this);
    adbexec->setProcessChannelMode(QProcess::MergedChannels);
    auto *timer = new QTimer(adbexec);
    timer->setSingleShot(true);
    QPointer<QObject> receiver(context);
    auto timedOut = std::make_shared<bool>(false);
    connect(timer, &QTimer::timeout, adbexec, [adbexec, timedOut]()
    {
        *timedOut = true;
        adbexec->kill();
    });
    const auto finish = [this, adbexec, adbCommand, receiver, done = std::move(done), timedOut, timeoutMs](bool failedToStart)
    {
        const QString result = QString::fromUtf8(adbexec->readAll());
        adbexec->deleteLater();
        report(adbCommand, result, failedToStart, *timedOut, timeoutMs);
        if (receiver)
            {
                done(result);
            }
    };
    connect(adbexec, &QProcess::finished, this, [finish]() { finish(false); });
    //a program that does not start never finishes
    connect(adbexec, &QProcess::errorOccurred, this, [finish](QProcess::ProcessError error)
    {
        if (error == QProcess::FailedToStart)
            {
                finish(true);
            }
    });
    qCDebug(lcAdb).noquote() << "adb (async)" << adbCommand;
    adbexec->start(adbBinary, adbCommand.split(' '));
    timer->start(timeoutMs);
}

void AdbClient::report(const QString &adbCommand, const QString &output, bool failedToStart, bool timedOut, int timeoutMs)
{
    Adb::Error error;
    if (failedToStart)
        {
            error = Adb::Error{Adb::ErrorKind::AdbMissing, adbBinary};
        }
    else if (timedOut)
        {
            error = Adb::Error{Adb::ErrorKind::Timeout, QString("%1 s: adb %2").arg(timeoutMs / 1000).arg(adbCommand)};
        }
    else
        {
            error = Adb::classify(output);
        }
    if (error.isDeviceProblem())
        {
            if (!(error == problemNow))
                {
                    problemNow = error;
                    emit problem(error);
                }
        }
    else if (problemNow.isError() && !error.isError())
        {
            //went fine again
            problemNow = Adb::Error();
            emit problem(problemNow);
        }
}

/* I know it's little bit stupid but it does what I want
 * the first item appended to list is prefarable to launch
 */
QString AdbClient::locate()
{
    QString returnpath = "";
    qCDebug(lcAdb).noquote() << "Choosing ADB path";
    QSettings s;
    if (s.contains("adbPath"))
        {
            returnpath = s.value("adbPath").toString();
            qCInfo(lcAdb).noquote() << "adb set in the settings:" << returnpath;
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
    qCInfo(lcAdb).noquote() << "adb found:" << returnpath;
    return returnpath;
}
