/* Author: Yuriy Kuzin
 */
#include "fileactivitymonitor.h"

#include <QHash>
#include <QSet>
#include <QTextStream>
#include "parsers.h"
#include "processactions.h"
#include "timestamp.h"

FileActivityMonitor::FileActivityMonitor(AdbClient *adbClient, QObject *parent) : QObject(parent), adb(adbClient)
{
    events_model = new QStandardItemModel(0, 0, this);
    events_model->setHorizontalHeaderLabels({tr("Time"), tr("Event"), tr("Path"), tr("PID")});
    files_model = new QStandardItemModel(0, 0, this);
    files_model->setHorizontalHeaderLabels({tr("PID"), tr("FD"), tr("File")});
    stream = new AdbStream(this);
    connect(stream, &AdbStream::lines, this, &FileActivityMonitor::applyWatchLines);
    connect(stream, &AdbStream::frame, this, [this](const QString &round)
    {
        double seconds = 0;
        if (sinceLast.isValid())
            {
                seconds = sinceLast.restart() / 1000.0;
            }
        else
            {
                sinceLast.start();
            }
        applyFilesRound(round, Timestamp::now(), seconds);
    });
    connect(stream, &AdbStream::stopped, this, &FileActivityMonitor::stopped);
}

FileActivityMonitor::~FileActivityMonitor() = default;

void FileActivityMonitor::watchFolder(const QString &serial, const QString &folder, bool subfolders, bool asRoot)
{
    current = Mode::Folder;
    files_model->setRowCount(0);
    start(serial, FileSystem::watchCommand(folder, subfolders), asRoot, ProcessActions::packageOfFolder(folder));
}

void FileActivityMonitor::watchProcess(const QString &serial, const QString &name, int seconds, bool asRoot)
{
    current = Mode::Process;
    files_model->setRowCount(0);
    previous.clear();
    firstRound = true;
    sinceLast.invalidate();
    start(serial, FileSystem::processFilesCommand(name, seconds), asRoot, ProcessActions::packageOf(name));
}

void FileActivityMonitor::start(const QString &serial, const QString &command, bool asRoot, const QString &package)
{
    appPackage = asRoot ? QString() : package;
    asApp = false;
    const QString wrapped = asRoot ? ProcessActions::asRoot(command)
                            : appPackage.isEmpty() ? command : ProcessActions::asAppOrShell(appPackage, command);
    //the folder watch is lines, the process mode rounds
    stream->start(adb->binary(), {"-s", serial, "shell", wrapped},
                  current == Mode::Process ? FileSystem::filesMarker() : QString());
    emit started();
}

void FileActivityMonitor::stop()
{
    stream->stop();
}

void FileActivityMonitor::clearEvents()
{
    events_model->setRowCount(0);
}

void FileActivityMonitor::applyWatchLines(const QStringList &lines)
{
    const QString time = Timestamp::now();
    const qint64 before = eventCount;
    for (const QString &line : lines)
        {
            applyWatchLine(line, time);
        }
    trimEvents();
    if (eventCount != before)
        {
            emit eventsAdded(int(eventCount - before));
        }
}

void FileActivityMonitor::applyWatchLine(const QString &line, const QString &time)
{
    const QString text = line.trimmed();
    if (text == ProcessActions::runAsMarker())
        {
            asApp = true;
            return;
        }
    //"__APM_WATCH__ 12" at the start, the bare marker every 2 s (it ends the watch once adb is gone)
    if (text.startsWith(FileSystem::watchMarker()))
        {
            const QString count = text.mid(FileSystem::watchMarker().size()).trimmed();
            if (!count.isEmpty())
                {
                    if (count == "0")
                        {
                            emit status(tr("No such folder (or not readable: root may be needed)"));
                        }
                    else
                        {
                            emit status(asApp ? tr("Watching %n folder(s) as %1 (run-as)", "", count.toInt()).arg(appPackage)
                                              : tr("Watching %n folder(s)", "", count.toInt()));
                        }
                }
            return;
        }
    const FileSystem::FileEvent event = FileSystem::parseInotify(line);
    if (event.codes.isEmpty())
        {
            //su's or the shell's complaints
            if (!text.isEmpty())
                {
                    emit status(text);
                }
            return;
        }
    addEvent(time, event);
}

void FileActivityMonitor::applyFilesRound(const QString &text, const QString &time, double seconds)
{
    //before the first round's processes
    if (!asApp && text.contains(ProcessActions::runAsMarker()))
        {
            asApp = true;
        }
    const QList<FileSystem::ProcessFiles> now = FileSystem::parseProcessFiles(text);
    showOpenFiles(now);
    QStringList notes;
    if (asApp)
        {
            notes << tr("as %1 (run-as)").arg(appPackage);
        }
    for (const FileSystem::ProcessFiles &process : now)
        {
            if (!process.error.isEmpty())
                {
                    QString why;
                    if (process.error.contains("denied", Qt::CaseInsensitive))
                        {
                            why = " " + (appPackage.isEmpty() ? tr("(another user's process: root is needed)")
                                                              : tr("(the app is not debuggable: root is needed)"));
                        }
                    notes << QString("%1: %2").arg(process.pid).arg(process.error) + why;
                }
        }
    //how much it reads and writes: from io, between the rounds
    QHash<qint64, FileSystem::ProcessFiles> before;
    for (const FileSystem::ProcessFiles &process : previous)
        {
            before.insert(process.pid, process);
        }
    for (const FileSystem::ProcessFiles &process : now)
        {
            if (process.io.isEmpty())
                {
                    continue;
                }
            const auto old = before.constFind(process.pid);
            if (old != before.constEnd() && !old->io.isEmpty() && seconds > 0)
                {
                    const auto rate = [&](const QString &key) { return FileSystem::formatBytes(qMax<qint64>(0, process.io.value(key) - old->io.value(key)) / seconds) + "/s"; };
                    notes << tr("%1: reads %2 (from storage %3), writes %4 (to storage %5)")
                                 .arg(process.pid)
                                 .arg(rate("rchar"), rate("read_bytes"), rate("wchar"), rate("write_bytes"));
                }
            else
                {
                    notes << tr("%1: read %2, written %3 since it started")
                                 .arg(process.pid)
                                 .arg(FileSystem::formatBytes(process.io.value("rchar")), FileSystem::formatBytes(process.io.value("wchar")));
                }
        }
    if (now.isEmpty())
        {
            notes << tr("No process with that name (it starts to be watched when it runs)");
        }
    emit status(notes.join("; "));
    //the first round: the files open already are not news
    const qint64 added = eventCount;
    if (!firstRound)
        {
            for (const FileSystem::FileEvent &event : FileSystem::diffProcessFiles(previous, now))
                {
                    addEvent(time, event);
                }
        }
    firstRound = false;
    previous = now;
    trimEvents();
    if (eventCount != added)
        {
            emit eventsAdded(int(eventCount - added));
        }
}

void FileActivityMonitor::showOpenFiles(const QList<FileSystem::ProcessFiles> &now)
{
    //changed in place: the rows still open keep their place, so the selection and the scrolling stay
    QHash<QPair<qint64, int>, QString> open;
    for (const FileSystem::ProcessFiles &process : now)
        {
            for (auto it = process.fds.cbegin(); it != process.fds.cend(); ++it)
                {
                    open.insert({process.pid, it.key()}, it.value());
                }
        }
    QSet<QPair<qint64, int>> shown;
    for (int row = files_model->rowCount() - 1; row >= 0; --row)
        {
            const QPair<qint64, int> key{files_model->item(row, 0)->data(Qt::DisplayRole).toLongLong(),
                                         files_model->item(row, 1)->data(Qt::DisplayRole).toInt()};
            const auto file = open.constFind(key);
            if (file == open.constEnd())
                {
                    files_model->removeRow(row);
                    continue;
                }
            shown.insert(key);
            if (files_model->item(row, 2)->text() != file.value())
                {
                    files_model->item(row, 2)->setText(file.value());
                }
        }
    for (const FileSystem::ProcessFiles &process : now)
        {
            for (auto it = process.fds.cbegin(); it != process.fds.cend(); ++it)
                {
                    if (shown.contains({process.pid, it.key()}))
                        {
                            continue;
                        }
                    auto *pid = new QStandardItem();
                    pid->setData(process.pid, Qt::DisplayRole);
                    auto *fd = new QStandardItem();
                    fd->setData(it.key(), Qt::DisplayRole);
                    files_model->appendRow({pid, fd, new QStandardItem(it.value())});
                }
        }
}

void FileActivityMonitor::addEvent(const QString &time, const FileSystem::FileEvent &event)
{
    auto *what = new QStandardItem(FileSystem::eventNames(event.codes));
    what->setData(event.codes, codesRole);
    auto *pid = new QStandardItem();
    if (event.pid >= 0)
        {
            pid->setData(event.pid, Qt::DisplayRole);
        }
    events_model->appendRow({new QStandardItem(time), what, new QStandardItem(event.path), pid});
    eventCount++;
}

void FileActivityMonitor::trimEvents()
{
    //once for a whole chunk: one row off the front for every event of a burst moved all the others each time
    if (events_model->rowCount() > maxEvents)
        {
            events_model->removeRows(0, events_model->rowCount() - maxEvents);
        }
}
