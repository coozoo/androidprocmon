/* Author: Yuriy Kuzin
 * Devices plugged in and out, as adb sees them (adb track-devices): no Refresh needed.
 */
#ifndef DEVICEWATCHER_H
#define DEVICEWATCHER_H

#include <QList>
#include <QObject>
#include <QProcess>
#include <QStringList>
#include <QTimer>
#include "adberror.h"

// Keeps "adb track-devices -l" running: adb answers with the whole list at once, and again on
// every change. When adb ends (its server killed, restarted by another adb) it is started again
// after a pause; an old adb that does not know "-l" gets the plain form.
class DeviceWatcher : public QObject
{
    Q_OBJECT
public:
    explicit DeviceWatcher(QObject *parent = nullptr);
    ~DeviceWatcher();

    void start(const QString &adbBinary);
    void stop();
    bool isWatching() const { return process->state() != QProcess::NotRunning; }

    // the lists in buffer ("%04x" length, then that many bytes of "adb devices -l" lines), taken out;
    // the start of an unfinished one stays
    static QStringList takeLists(QByteArray &buffer);

signals:
    void devicesChanged(const QList<Adb::Device> &devices);

private:
    void launch();

    QProcess *process;
    QTimer restartTimer;
    QString binary;
    QByteArray buffer;
    bool longFormat = true;
    bool stopping = false;
    // pause before starting again, grows while adb keeps ending at once
    int restartDelay = 1000;
};

#endif // DEVICEWATCHER_H
