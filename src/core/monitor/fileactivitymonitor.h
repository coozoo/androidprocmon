/* Author: Yuriy Kuzin
 * File activity: what happens to the files of a folder (inotifyd: created, modified, deleted, moved...),
 * or which files a process has open (opened, closed) and how much it reads and writes.
 */
#ifndef FILEACTIVITYMONITOR_H
#define FILEACTIVITYMONITOR_H

#include <QElapsedTimer>
#include <QObject>
#include <QProcess>
#include <QStandardItemModel>
#include "adbclient.h"
#include "filesystem.h"

class FileActivityMonitor : public QObject
{
    Q_OBJECT
public:
    enum class Mode { Folder, Process };
    //the events kept (the oldest go)
    static const int maxEvents = 20000;
    //the event's inotifyd letters, on the Event column
    static const int codesRole = Qt::UserRole + 1;

    explicit FileActivityMonitor(AdbClient *adbClient, QObject *parent = nullptr);
    ~FileActivityMonitor();

    //Time, Event, Path, PID
    QStandardItemModel *events() const { return events_model; }
    //the process mode: PID, FD, File
    QStandardItemModel *openFiles() const { return files_model; }
    bool isRunning() const { return stream->state() != QProcess::NotRunning; }
    Mode mode() const { return current; }

    void watchFolder(const QString &serial, const QString &folder, bool subfolders, bool asRoot);
    void watchProcess(const QString &serial, const QString &name, int seconds, bool asRoot);
    void stop();
    void clearEvents();

    //output of the folder watch, a line; of the process mode, a round (without the marker)
    void applyWatchLine(const QString &line, const QString &time);
    void applyFilesRound(const QString &text, const QString &time, double seconds);

signals:
    void started();
    void stopped(const QString &why);
    //what is watched and how it goes: "12 folders", "4076: Permission denied (root is needed)", the io rates
    void status(const QString &text);
    void eventsAdded(int count);

private:
    void start(const QString &serial, const QString &command, bool asRoot);
    void read();
    void addEvent(const QString &time, const FileSystem::FileEvent &event);
    //the oldest events out down to maxEvents
    void trimEvents();

    AdbClient *adb;
    QProcess *stream;
    QString buffer;
    bool stopping = false;
    //stopped to be started again: no stopped() for it
    bool restarting = false;
    Mode current = Mode::Folder;
    QStandardItemModel *events_model;
    QStandardItemModel *files_model;
    //events added so far (the table keeps the last maxEvents of them)
    qint64 eventCount = 0;
    QList<FileSystem::ProcessFiles> previous;
    bool firstRound = true;
    QElapsedTimer sinceLast;
};

#endif // FILEACTIVITYMONITOR_H
