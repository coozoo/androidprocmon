/* Author: Yuriy Kuzin
 */
#include "fileactivitymonitor.h"

#include <QHash>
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
    stream = new QProcess(this);
    stream->setProcessChannelMode(QProcess::MergedChannels);
    connect(stream, &QProcess::readyRead, this, &FileActivityMonitor::read);
    connect(stream, &QProcess::finished, this, [this](int exitCode)
    {
        const bool asked = stopping;
        stopping = false;
        //started again (another interval or target): the old one ending is no stop
        if (restarting)
            {
                buffer.clear();
                return;
            }
        const QString rest = buffer.trimmed();
        buffer.clear();
        emit stopped(asked ? QString() : (rest.isEmpty() ? tr("adb ended (exit code %1)").arg(exitCode) : rest.right(300)));
    });
}

FileActivityMonitor::~FileActivityMonitor()
{
    stream->disconnect(this);
}

void FileActivityMonitor::watchFolder(const QString &serial, const QString &folder, bool subfolders, bool asRoot)
{
    current = Mode::Folder;
    files_model->setRowCount(0);
    start(serial, FileSystem::watchCommand(folder, subfolders), asRoot);
}

void FileActivityMonitor::watchProcess(const QString &serial, const QString &name, int seconds, bool asRoot)
{
    current = Mode::Process;
    files_model->setRowCount(0);
    previous.clear();
    firstRound = true;
    sinceLast.invalidate();
    start(serial, FileSystem::processFilesCommand(name, seconds), asRoot);
}

void FileActivityMonitor::start(const QString &serial, const QString &command, bool asRoot)
{
    restarting = isRunning();
    stop();
    restarting = false;
    buffer.clear();
    const QStringList arguments{"-s", serial, "shell", asRoot ? ProcessActions::asRoot(command) : command};
    QTextStream(stdout) << "file activity: " << arguments.join(' ') << Qt::endl;
    stream->start(adb->binary(), arguments);
    emit started();
}

void FileActivityMonitor::stop()
{
    if (stream->state() != QProcess::NotRunning)
        {
            stopping = true;
            stream->kill();
            stream->waitForFinished(3000);
        }
}

void FileActivityMonitor::clearEvents()
{
    events_model->setRowCount(0);
}

void FileActivityMonitor::read()
{
    buffer += QString::fromUtf8(stream->readAll());
    const QString time = Timestamp::now();
    if (current == Mode::Process)
        {
            for (const QString &round : parsers::takeFrames(buffer, FileSystem::filesMarker()))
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
                    applyFilesRound(round, time, seconds);
                }
            return;
        }
    //whole lines only
    const int end = int(buffer.lastIndexOf('\n'));
    if (end < 0)
        {
            return;
        }
    const QStringList lines = buffer.left(end).split('\n');
    buffer.remove(0, end + 1);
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
    //"__APM_WATCH__ 12" at the start, the bare marker every 2 s (it ends the watch once adb is gone)
    if (text.startsWith(FileSystem::watchMarker()))
        {
            const QString count = text.mid(FileSystem::watchMarker().size()).trimmed();
            if (!count.isEmpty())
                {
                    emit status(count == "0" ? tr("No such folder (or not readable: root may be needed)") : tr("Watching %n folder(s)", "", count.toInt()));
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
    const QList<FileSystem::ProcessFiles> now = FileSystem::parseProcessFiles(text);
    //the files open now
    files_model->setRowCount(0);
    QStringList notes;
    for (const FileSystem::ProcessFiles &process : now)
        {
            if (!process.error.isEmpty())
                {
                    notes << QString("%1: %2").arg(process.pid).arg(process.error)
                                 + (process.error.contains("denied", Qt::CaseInsensitive) ? " " + tr("(another user's process: root is needed)") : QString());
                    continue;
                }
            for (auto it = process.fds.cbegin(); it != process.fds.cend(); ++it)
                {
                    auto *pid = new QStandardItem();
                    pid->setData(process.pid, Qt::DisplayRole);
                    auto *fd = new QStandardItem();
                    fd->setData(it.key(), Qt::DisplayRole);
                    files_model->appendRow({pid, fd, new QStandardItem(it.value())});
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
