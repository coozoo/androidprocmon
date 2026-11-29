/* Author: Yuriy Kuzin
 * Runs adb: finds the binary, executes short commands (waiting, or not), tells what went wrong.
 */
#ifndef ADBCLIENT_H
#define ADBCLIENT_H

#include <QObject>
#include <QString>
#include <functional>
#include "adberror.h"

class AdbClient : public QObject
{
    Q_OBJECT
public:
    explicit AdbClient(QObject *parent = nullptr);

    void setBinary(const QString &binary);
    QString binary() const;

    //how long a command may take before it is killed (a device that hangs)
    static const int defaultTimeout = 15000;

    //adbCommand - arguments separated by single spaces, like "-s serial shell getprop ro.build.version.sdk"
    //blocks until adb ends (at most timeoutMs), returns stdout (or merged output)
    QString execute(QString adbCommand, int timeoutMs = defaultTimeout);
    //the same without blocking: done gets the output once adb ended (not when context is gone first)
    void executeAsync(const QString &adbCommand, QObject *context, std::function<void(const QString &)> done,
                      int timeoutMs = defaultTimeout);

    //the last problem with adb or the device (None after a command went fine again)
    Adb::Error lastProblem() const { return problemNow; }

    //adb path: the "adbPath" setting, else the first adb found next to the program or in usual places
    static QString locate();

signals:
    //a problem with adb or the device appeared, changed, or went away (None)
    void problem(const Adb::Error &error);

private:
    //what a finished command tells about adb and the device
    void report(const QString &adbCommand, const QString &output, bool failedToStart, bool timedOut, int timeoutMs);

    QString adbBinary = "adb";
    Adb::Error problemNow;
};

#endif // ADBCLIENT_H
