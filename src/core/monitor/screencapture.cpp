/* Author: Yuriy Kuzin
 */
#include "screencapture.h"
#include "apmlog.h"

#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include "filetransfer.h"
#include "shellquote.h"

ScreenCapture::ScreenCapture(QObject *parent) : QObject(parent)
{
    shot = new QProcess(this);
    record = new QProcess(this);
    record->setProcessChannelMode(QProcess::MergedChannels);
    pull = new QProcess(this);
    pull->setProcessChannelMode(QProcess::MergedChannels);
    connect(shot, &QProcess::finished, this, [this](int exitCode, QProcess::ExitStatus status)
    {
        const QString path = shotLocal;
        QFile file(path);
        QByteArray head;
        if (file.open(QIODevice::ReadOnly))
            {
                head = file.read(512);
                file.close();
            }
        if (status == QProcess::NormalExit && exitCode == 0 && isPng(head))
            {
                emit screenshotSaved(path);
                return;
            }
        //what came is the device's complaint, not a picture
        QFile::remove(path);
        const QString said = QString::fromUtf8(head + shot->readAllStandardError()).trimmed();
        emit failed(said.isEmpty() ? tr("No picture came from the device") : FileTransfer::adbError(said, exitCode));
    });
    connect(shot, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error)
    {
        if (error == QProcess::FailedToStart)
            {
                emit failed(tr("adb did not start: %1").arg(shot->errorString()));
            }
    });
    connect(record, &QProcess::started, this, [this]()
    {
        clock.start();
        emit recordingStarted();
    });
    connect(record, &QProcess::finished, this, &ScreenCapture::recordFinished);
    connect(record, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error)
    {
        if (error == QProcess::FailedToStart)
            {
                recording = false;
                emit failed(tr("adb did not start: %1").arg(record->errorString()));
            }
    });
    connect(pull, &QProcess::finished, this, [this](int exitCode, QProcess::ExitStatus status)
    {
        pulled(status == QProcess::NormalExit ? exitCode : -1);
    });
}

ScreenCapture::~ScreenCapture()
{
    shot->disconnect(this);
    record->disconnect(this);
    pull->disconnect(this);
    if (recording)
        {
            //the device's screenrecord goes on without adb: stopped, and its file not left behind
            QProcess::startDetached(binary, {"-s", serialNow, "shell", stopCommand(remote) + "; sleep 2; " + removeCommand(remote)});
            stopProcess(record);
        }
    else if (pull->state() != QProcess::NotRunning)
        {
            //the video was being copied: neither its part here nor the device's file is left behind
            stopProcess(pull);
            QFile::remove(local);
            QProcess::startDetached(binary, {"-s", serialNow, "shell", removeCommand(remote)});
        }
    if (shot->state() != QProcess::NotRunning)
        {
            stopProcess(shot);
            QFile::remove(shotLocal);
        }
    //the device's cleanups still going on: done again without anybody waiting for them
    const QList<QProcess *> shells = findChildren<QProcess *>(QString(), Qt::FindDirectChildrenOnly);
    for (QProcess *process : shells)
        {
            if (process != shot && process != record && process != pull && process->state() != QProcess::NotRunning)
                {
                    QProcess::startDetached(process->program(), process->arguments());
                    stopProcess(process);
                }
        }
}

void ScreenCapture::stopProcess(QProcess *process)
{
    process->kill();
    process->waitForFinished(2000);
}

QStringList ScreenCapture::screenshotArguments(const QString &serial)
{
    return {"-s", serial, "exec-out", "screencap -p"};
}

QString ScreenCapture::remotePath(qint64 stamp)
{
    return QString("/data/local/tmp/apm_screen_%1.mp4").arg(stamp);
}

QString ScreenCapture::recordCommand(const QString &remote, int seconds)
{
    return QString("screenrecord --time-limit %1 %2").arg(qBound(1, seconds, int(kMaxSeconds))).arg(Shell::quote(remote));
}

QString ScreenCapture::stopCommand(const QString &remote)
{
    return "pkill -INT -f " + Shell::quote("screenrecord .*" + Shell::escapeEre(remote));
}

QString ScreenCapture::removeCommand(const QString &remote)
{
    return "rm -f " + Shell::quote(remote);
}

bool ScreenCapture::isPng(const QByteArray &head)
{
    return head.startsWith("\x89PNG\r\n\x1a\n");
}

void ScreenCapture::screenshot(const QString &adbBinary, const QString &serial, const QString &localPath)
{
    if (isTakingScreenshot() || serial.isEmpty())
        {
            return;
        }
    shotLocal = localPath;
    shot->setStandardOutputFile(localPath, QIODevice::Truncate);
    const QStringList arguments = screenshotArguments(serial);
    qCInfo(lcAdb).noquote() << "adb" << arguments.join(' ');
    shot->start(adbBinary, arguments);
}

void ScreenCapture::startRecording(const QString &adbBinary, const QString &serial, const QString &localPath, int seconds)
{
    if (recording || pull->state() != QProcess::NotRunning || serial.isEmpty())
        {
            return;
        }
    binary = adbBinary;
    serialNow = serial;
    local = localPath;
    remote = remotePath(QDateTime::currentMSecsSinceEpoch());
    recording = true;
    const QStringList arguments = {"-s", serial, "shell", recordCommand(remote, seconds)};
    qCInfo(lcAdb).noquote() << "adb" << arguments.join(' ');
    record->start(adbBinary, arguments);
}

void ScreenCapture::stopRecording()
{
    if (!recording)
        {
            return;
        }
    adbShell(stopCommand(remote));
}

void ScreenCapture::adbShell(const QString &command)
{
    auto *process = new QProcess(this);
    connect(process, &QProcess::finished, process, &QObject::deleteLater);
    connect(process, &QProcess::errorOccurred, process, [process](QProcess::ProcessError error)
    {
        if (error == QProcess::FailedToStart)
            {
                process->deleteLater();
            }
    });
    qCInfo(lcAdb).noquote() << "adb -s" << serialNow << "shell" << command;
    process->start(binary, {"-s", serialNow, "shell", command});
}

//screenrecord ended (stopped, its time up, or it failed): the video is copied when there is one
void ScreenCapture::recordFinished()
{
    if (!recording)
        {
            return;
        }
    recording = false;
    const QString said = QString::fromUtf8(record->readAll()).trimmed();
    //"ERROR: unable to create video encoder", "screenrecord: not found"...
    if (said.contains("ERROR") || said.contains("not found"))
        {
            adbShell(removeCommand(remote));
            emit failed(said.split('\n').last().trimmed());
            return;
        }
    const QStringList arguments = FileTransfer::pullArguments(serialNow, remote, local);
    qCInfo(lcAdb).noquote() << "adb" << arguments.join(' ');
    pull->start(binary, arguments);
}

void ScreenCapture::pulled(int exitCode)
{
    const QString said = QString::fromUtf8(pull->readAll());
    adbShell(removeCommand(remote));
    if (exitCode == 0 && QFileInfo(local).size() > 0)
        {
            emit recordingSaved(local);
            return;
        }
    QFile::remove(local);
    emit failed(FileTransfer::adbError(said, exitCode));
}
