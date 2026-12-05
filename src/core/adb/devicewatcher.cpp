/* Author: Yuriy Kuzin
 */
#include "devicewatcher.h"
#include "apmlog.h"

#include <QDebug>

DeviceWatcher::DeviceWatcher(QObject *parent) : QObject(parent)
{
    process = new QProcess(this);
    restartTimer.setSingleShot(true);
    connect(&restartTimer, &QTimer::timeout, this, &DeviceWatcher::launch);
    connect(process, &QProcess::readyReadStandardOutput, this, [this]()
    {
        buffer += process->readAllStandardOutput();
        const QStringList lists = takeLists(buffer);
        for (const QString &list : lists)
            {
                restartDelay = 1000;
                emit devicesChanged(Adb::parseDevices(list));
            }
    });
    connect(process, &QProcess::finished, this, [this]()
    {
        if (stopping)
            {
                return;
            }
        const QString said = QString::fromUtf8(process->readAllStandardError() + buffer);
        //an old adb: "-l" is not an option of track-devices there
        if (longFormat && (said.contains("usage", Qt::CaseInsensitive) || said.contains("unknown option")))
            {
                longFormat = false;
                restartDelay = 0;
            }
        qCDebug(lcAdb) << "device watcher: adb ended, again in" << restartDelay << "ms:" << said.trimmed();
        restartTimer.start(restartDelay);
        restartDelay = qMin(restartDelay * 2 + 500, 10000);
    });
    connect(process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error)
    {
        //no adb at all: tried again now and then (it may be downloaded meanwhile)
        if (error == QProcess::FailedToStart && !stopping)
            {
                restartTimer.start(10000);
            }
    });
}

DeviceWatcher::~DeviceWatcher()
{
    //nobody is listening anymore: the process is stopped here, not left to be killed with this object
    process->disconnect(this);
    stop();
}

void DeviceWatcher::start(const QString &adbBinary)
{
    stop();
    binary = adbBinary;
    longFormat = true;
    restartDelay = 1000;
    launch();
}

void DeviceWatcher::stop()
{
    restartTimer.stop();
    if (process->state() != QProcess::NotRunning)
        {
            stopping = true;
            process->kill();
            process->waitForFinished(2000);
            stopping = false;
        }
    buffer.clear();
}

void DeviceWatcher::launch()
{
    buffer.clear();
    QStringList arguments{"track-devices"};
    if (longFormat)
        {
            arguments << "-l";
        }
    process->start(binary, arguments);
}

QStringList DeviceWatcher::takeLists(QByteArray &buffer)
{
    QStringList lists;
    while (buffer.size() >= 4)
        {
            bool ok = false;
            const int length = buffer.left(4).toInt(&ok, 16);
            if (!ok)
                {
                    //not adb's protocol (a message of adb's): dropped up to the end of its line
                    const int end = buffer.indexOf('\n');
                    buffer.remove(0, end < 0 ? buffer.size() : end + 1);
                    continue;
                }
            if (buffer.size() < 4 + length)
                {
                    break;
                }
            lists << QString::fromUtf8(buffer.mid(4, length));
            buffer.remove(0, 4 + length);
        }
    return lists;
}
