/* Author: Yuriy Kuzin
 */
#include "consolesession.h"

#include <QRegularExpression>

ConsoleSession::ConsoleSession(AdbClient *adbClient, QObject *parent) : QObject(parent), adb(adbClient)
{
    process = new QProcess(this);
    process->setProcessChannelMode(QProcess::MergedChannels);
    connect(process, &QProcess::readyRead, this, &ConsoleSession::read);
    connect(process, &QProcess::finished, this, [this]()
    {
        read();
        const bool wasStopping = stopping;
        stopping = false;
        queue.clear();
        if (!wasStopping)
            {
                const QString rest = buffer.trimmed();
                buffer.clear();
                emit ended(rest.isEmpty() ? tr("adb ended") : rest.split('\n').last().trimmed());
            }
        buffer.clear();
    });
    connect(process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error)
    {
        if (error == QProcess::FailedToStart)
            {
                queue.clear();
                emit ended(tr("adb did not start: %1").arg(process->errorString()));
            }
    });
}

ConsoleSession::~ConsoleSession()
{
    //nobody is listening anymore: the process is stopped here, not left to be killed with this object
    process->disconnect(this);
    stop();
}

void ConsoleSession::setSerial(const QString &serial)
{
    if (serial != deviceSerial)
        {
            stop();
            deviceSerial = serial;
            directory.clear();
        }
}

void ConsoleSession::setRoot(bool asRoot)
{
    root = asRoot;
    if (!isOpen())
        {
            return;
        }
    if (root)
        {
            send("su", true, true);
        }
    else
        {
            //out of root: a shell of its own again, in the same place
            const QString back = directory;
            stop();
            start();
            if (!back.isEmpty())
                {
                    send("cd '" + back + "'", true);
                }
        }
}

void ConsoleSession::start()
{
    buffer.clear();
    queue.clear();
    process->start(adb->binary(), {"-s", deviceSerial, "shell"});
    //where the shell is, for the first prompt already
    send(":", true);
    if (root)
        {
            send("su", true, true);
        }
}

void ConsoleSession::send(const QString &command, bool silent, bool rootCheck)
{
    queue.append(Pending{command, silent, rootCheck});
    process->write((command + "\nprintf '\\n" + marker() + " %s %s\\n' \"$?\" \"$PWD\"\n").toUtf8());
}

bool ConsoleSession::isBusy() const
{
    for (const Pending &pending : queue)
        {
            if (!pending.silent)
                {
                    return true;
                }
        }
    return false;
}

void ConsoleSession::run(const QString &command)
{
    if (!isOpen())
        {
            start();
        }
    send(command, false);
}

void ConsoleSession::interrupt()
{
    const QString back = directory;
    stop();
    start();
    if (!back.isEmpty())
        {
            send("cd '" + back + "'", true);
        }
}

void ConsoleSession::stop()
{
    if (isOpen())
        {
            stopping = true;
            process->kill();
            process->waitForFinished(2000);
        }
    queue.clear();
    buffer.clear();
}

QString ConsoleSession::folderToList(const QString &word, const QString &cwd)
{
    const int slash = int(word.lastIndexOf('/'));
    QString folder = slash < 0 ? QString() : word.left(slash + 1);
    if (!folder.startsWith('/'))
        {
            folder = (cwd.isEmpty() ? QString("/") : cwd + "/") + folder;
        }
    if (folder.isEmpty())
        {
            folder = "/";
        }
    return folder;
}

ConsoleSession::Completion ConsoleSession::complete(const QString &word, const QString &listing)
{
    const int slash = int(word.lastIndexOf('/'));
    const QString folderPart = word.left(slash + 1);
    const QString prefix = word.mid(slash + 1);
    QStringList matches;
    for (const QString &line : listing.split('\n'))
        {
            const QString entry = line.trimmed();
            if (entry.isEmpty() || entry == "./" || entry == "../" || entry.contains(": "))
                {
                    continue;
                }
            if (entry.startsWith(prefix) && (prefix.startsWith('.') || !entry.startsWith('.')))
                {
                    matches << entry;
                }
        }
    Completion completion;
    completion.word = word;
    if (matches.isEmpty())
        {
            return completion;
        }
    QString common = matches.first();
    for (const QString &match : std::as_const(matches))
        {
            int same = 0;
            while (same < common.size() && same < match.size() && common[same] == match[same])
                {
                    ++same;
                }
            common.truncate(same);
        }
    completion.word = folderPart + common;
    if (matches.size() > 1)
        {
            completion.candidates = matches;
        }
    return completion;
}

QString ConsoleSession::stripAnsi(const QString &text)
{
    static const QRegularExpression ansi("\\x1B(?:\\[[0-9;?]*[ -/]*[@-~]|\\][^\\x07]*\\x07|[@-Z\\\\-_])");
    QString clean = text;
    clean.remove(ansi);
    return clean;
}

void ConsoleSession::read()
{
    buffer += QString::fromUtf8(process->readAll()).remove('\r');
    const QString start = "\n" + marker() + " ";
    while (true)
        {
            const int at = int(buffer.indexOf(start));
            const int lineEnd = at < 0 ? -1 : int(buffer.indexOf('\n', at + 1));
            if (lineEnd < 0)
                {
                    break;
                }
            const QString text = buffer.left(at);
            const QStringList status = buffer.mid(at + start.size(), lineEnd - at - int(start.size())).split(' ');
            buffer.remove(0, lineEnd + 1);
            const Pending done = queue.isEmpty() ? Pending{QString(), false, false} : queue.takeFirst();
            const int code = status.value(0).toInt();
            directory = status.mid(1).join(' ');
            //the marker's own newline ended the last line: the text as it is
            if (!done.silent && !text.isEmpty())
                {
                    emit output(stripAnsi(text));
                }
            if (done.rootCheck)
                {
                    if (code != 0)
                        {
                            root = false;
                            emit rootFailed(code == 127 ? tr("su is not on this device (it is not rooted)")
                                                        : tr("su was refused: %1").arg(text.trimmed()));
                        }
                    continue;
                }
            if (!done.silent)
                {
                    emit finished(code, directory);
                }
        }
    //what is surely not the start of a marker goes out now (a long command shows as it runs)
    if (!queue.isEmpty() && !queue.first().silent)
        {
            const int keep = qMin(int(buffer.size()), int(start.size()));
            int cut = int(buffer.size()) - keep;
            //never cut a possible marker start in two
            const int newline = int(buffer.lastIndexOf('\n'));
            if (newline >= 0 && newline >= cut)
                {
                    cut = newline;
                }
            if (cut > 0)
                {
                    emit output(stripAnsi(buffer.left(cut)));
                    buffer.remove(0, cut);
                }
        }
}
