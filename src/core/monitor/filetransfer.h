/* Author: Yuriy Kuzin
 * Copies files between the device and the computer for the file browser, one after the other, without blocking:
 * adb pull / push where the shell can read, the file's bytes through run-as or su (adb exec-out) where only the
 * app or root can.
 */
#ifndef FILETRANSFER_H
#define FILETRANSFER_H

#include <QList>
#include <QObject>
#include <QProcess>
#include <QString>
#include <QStringList>

class FileTransfer : public QObject
{
    Q_OBJECT
public:
    //who reads the device's file: the shell (adb pull), the app (run-as), root (su)
    enum class Access {
        Shell,
        App,
        Root,
    };

    struct Item
    {
        QString remote;
        QString local;
        qint64 size = -1;  //as listed: a copy through run-as or su is checked against it (exec-out has no exit code)
    };

    explicit FileTransfer(QObject *parent = nullptr);
    ~FileTransfer();

    bool isRunning() const { return current >= 0; }
    //into localFolder, each under its device name; folders too through adb pull, only files otherwise
    void pull(const QString &adbBinary, const QString &serial, const QList<Item> &items, Access access,
              const QString &package = QString());
    //into the device's folder (adb push: where the shell can write)
    void push(const QString &adbBinary, const QString &serial, const QStringList &localPaths, const QString &remoteFolder);
    void cancel();

    static QStringList pullArguments(const QString &serial, const QString &remote, const QString &local);
    static QStringList pushArguments(const QString &serial, const QString &local, const QString &remoteFolder);
    //the file's bytes on stdout, the device's complaints left out (they would land in the file)
    static QStringList catArguments(const QString &serial, const QString &remote, Access access, const QString &package);
    //a device's file name as a file in the local folder: as it is, but on Windows by windowsName
    static QString localName(const QString &deviceName);
    //Windows' rules on any system: \ / : * ? " < > | and control characters become '_' (on the device they are
    //only characters; on Windows "..\x" or "C:\x" would leave the folder), a trailing dot or space too (Windows
    //drops them), a reserved name ("CON", "nul.txt", "COM1") gets a '_' before it
    static QString windowsName(const QString &name);
    //adb's last words when it failed ("adb: error: failed to stat remote object '/x': No such file or directory")
    static QString adbError(const QString &output, int exitCode);

signals:
    void progress(int done, int count, const QString &name);
    //errors: "name: why", one per item that failed
    void finished(int copied, const QStringList &errors);

private:
    void next();
    void itemDone(int exitCode, bool failedToStart);
    //a file whose copy was stopped half way
    static void removeCut(const QString &local);

    QProcess *process;
    QString binary, serialNow, packageNow;
    Access accessNow = Access::Shell;
    bool pulling = true;
    QList<Item> items;
    int current = -1;
    int copied = 0;
    QStringList errors;
};

#endif // FILETRANSFER_H
