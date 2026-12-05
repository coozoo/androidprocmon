/* Author: Yuriy Kuzin
 */
#include "adbstream.h"
#include "apmlog.h"

#include "parsers.h"

AdbStream::AdbStream(QObject *parent) : QObject(parent)
{
    process = new QProcess(this);
    connect(process, &QProcess::readyReadStandardOutput, this, &AdbStream::read);
    connect(process, &QProcess::readyReadStandardError, this, [this]() { errors += QString::fromUtf8(process->readAllStandardError()); });
    connect(process, &QProcess::finished, this, [this](int exitCode)
    {
        const bool asked = stopping;
        stopping = false;
        const QString rest = (errors.trimmed().isEmpty() ? buffer : errors).trimmed();
        buffer.clear();
        errors.clear();
        //started again (another interval or target): the old one ending is no stop
        if (restarting)
            {
                return;
            }
        emit stopped(asked ? QString() : (rest.isEmpty() ? tr("adb ended (exit code %1)").arg(exitCode) : rest.right(300)));
    });
    connect(process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error)
    {
        if (error == QProcess::FailedToStart && !restarting)
            {
                emit stopped(tr("adb did not start: %1").arg(process->errorString()));
            }
    });
}

AdbStream::~AdbStream()
{
    //nobody is listening anymore: the process is stopped here, not left to be killed with this object
    process->disconnect(this);
    stop();
}

void AdbStream::start(const QString &program, const QStringList &arguments, const QString &frameMarker, Channels channels)
{
    restarting = isRunning();
    stop();
    restarting = false;
    marker = frameMarker;
    buffer.clear();
    errors.clear();
    process->setProcessChannelMode(channels == Channels::Merged ? QProcess::MergedChannels : QProcess::SeparateChannels);
    qCInfo(lcAdb).noquote() << "adb stream:" << arguments.join(' ');
    process->start(program, arguments);
}

void AdbStream::stop()
{
    if (process->state() != QProcess::NotRunning)
        {
            stopping = true;
            //the loop on the device ends at its next write into the closed pipe
            process->kill();
            process->waitForFinished(3000);
        }
}

void AdbStream::read()
{
    buffer += QString::fromUtf8(process->readAllStandardOutput());
    if (!marker.isEmpty())
        {
            for (const QString &text : parsers::takeFrames(buffer, marker))
                {
                    emit frame(text);
                    //stopped by whom the frame went to
                    if (!isRunning())
                        {
                            return;
                        }
                }
            return;
        }
    const int end = int(buffer.lastIndexOf('\n'));
    if (end < 0)
        {
            return;
        }
    QStringList whole = buffer.left(end).split('\n');
    buffer.remove(0, end + 1);
    for (QString &line : whole)
        {
            if (line.endsWith('\r'))
                {
                    line.chop(1);
                }
        }
    emit lines(whole);
}
