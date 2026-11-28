/* Author: Yuriy Kuzin
 * Runs adb: finds the binary, executes short commands and waits for their output.
 */
#ifndef ADBCLIENT_H
#define ADBCLIENT_H

#include <QObject>
#include <QString>

class AdbClient : public QObject
{
    Q_OBJECT
public:
    explicit AdbClient(QObject *parent = nullptr);

    void setBinary(const QString &binary);
    QString binary() const;

    //adbCommand - arguments separated by single spaces, like "-s serial shell getprop ro.build.version.sdk"
    //blocks until adb ends, returns stdout (or merged output)
    QString execute(QString adbCommand) const;

    //adb path: the "adbPath" setting, else the first adb found next to the program or in usual places
    static QString locate();

private:
    QString adbBinary = "adb";
};

#endif // ADBCLIENT_H
