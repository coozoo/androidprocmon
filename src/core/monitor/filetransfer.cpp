/* Author: Yuriy Kuzin
 */
#include "filetransfer.h"
#include "apmlog.h"

#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include "processactions.h"
#include "shellquote.h"

FileTransfer::FileTransfer(QObject *parent) : QObject(parent)
{
    process = new QProcess(this);
    connect(process, &QProcess::finished, this, [this](int exitCode, QProcess::ExitStatus status)
    {
        itemDone(status == QProcess::NormalExit ? exitCode : -1, false);
    });
    connect(process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error)
    {
        if (error == QProcess::FailedToStart)
            {
                itemDone(-1, true);
            }
    });
}

FileTransfer::~FileTransfer()
{
    //nobody is told anymore; a copy going on is stopped, and what came of it is not left as if whole
    process->disconnect(this);
    if (process->state() != QProcess::NotRunning)
        {
            process->kill();
            process->waitForFinished(2000);
            if (pulling && current >= 0)
                {
                    removeCut(items.at(current).local);
                }
        }
}

void FileTransfer::removeCut(const QString &local)
{
    //a folder (adb pull) is left: what came into it is whole, and it may have been there before
    if (QFileInfo(local).isFile())
        {
            QFile::remove(local);
        }
}

QString FileTransfer::localName(const QString &deviceName)
{
#ifdef Q_OS_WIN
    return windowsName(deviceName);
#else
    return deviceName;
#endif
}

QString FileTransfer::windowsName(const QString &name)
{
    static const QString kForbidden = QStringLiteral("\\/:*?\"<>|");
    QString safe = name;
    for (QChar &c : safe)
        {
            if (c.unicode() < 32 || kForbidden.contains(c))
                {
                    c = QLatin1Char('_');
                }
        }
    for (qsizetype i = safe.size() - 1; i >= 0 && (safe.at(i) == QLatin1Char('.') || safe.at(i) == QLatin1Char(' ')); --i)
        {
            safe[i] = QLatin1Char('_');
        }
    static const QRegularExpression kReserved(QStringLiteral("^(CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9])(\\..*)?$"),
                                              QRegularExpression::CaseInsensitiveOption);
    if (kReserved.match(safe).hasMatch())
        {
            safe.prepend(QLatin1Char('_'));
        }
    return safe.isEmpty() ? QStringLiteral("_") : safe;
}

QStringList FileTransfer::pullArguments(const QString &serial, const QString &remote, const QString &local)
{
    return {"-s", serial, "pull", remote, local};
}

QStringList FileTransfer::pushArguments(const QString &serial, const QString &local, const QString &remoteFolder)
{
    return {"-s", serial, "push", local, remoteFolder.endsWith('/') ? remoteFolder : remoteFolder + "/"};
}

QStringList FileTransfer::catArguments(const QString &serial, const QString &remote, Access access, const QString &package)
{
    const QString cat = "cat " + Shell::quote(remote);
    QString command;
    switch (access)
        {
        case Access::Root:
            command = ProcessActions::asRoot(cat) + " 2>/dev/null";
            break;
        case Access::App:
            command = "run-as " + Shell::quote(package) + " " + cat + " 2>/dev/null";
            break;
        case Access::Shell:
            command = cat + " 2>/dev/null";
            break;
        }
    return {"-s", serial, "exec-out", command};
}

QString FileTransfer::adbError(const QString &output, int exitCode)
{
    QStringList lines = output.trimmed().split('\n', Qt::SkipEmptyParts);
    while (!lines.isEmpty() && lines.last().trimmed().isEmpty())
        {
            lines.removeLast();
        }
    QString last = lines.isEmpty() ? QString() : lines.last().trimmed();
    if (last.startsWith("adb: error: "))
        {
            last = last.mid(12);
        }
    if (!last.isEmpty())
        {
            return last;
        }
    return exitCode < 0 ? tr("adb stopped") : tr("adb ended with code %1").arg(exitCode);
}

void FileTransfer::pull(const QString &adbBinary, const QString &serial, const QList<Item> &list, Access access,
                        const QString &package)
{
    if (isRunning() || list.isEmpty())
        {
            return;
        }
    binary = adbBinary;
    serialNow = serial;
    accessNow = access;
    packageNow = package;
    pulling = true;
    items = list;
    current = -1;
    copied = 0;
    errors.clear();
    next();
}

void FileTransfer::push(const QString &adbBinary, const QString &serial, const QStringList &localPaths, const QString &remoteFolder)
{
    if (isRunning() || localPaths.isEmpty())
        {
            return;
        }
    binary = adbBinary;
    serialNow = serial;
    accessNow = Access::Shell;
    pulling = false;
    items.clear();
    for (const QString &local : localPaths)
        {
            Item item;
            item.local = local;
            item.remote = remoteFolder;
            items << item;
        }
    current = -1;
    copied = 0;
    errors.clear();
    next();
}

void FileTransfer::cancel()
{
    if (!isRunning())
        {
            return;
        }
    //what is left is not copied; the one going on is reported as stopped
    items = items.mid(0, current + 1);
    process->kill();
}

void FileTransfer::next()
{
    ++current;
    if (current >= items.size())
        {
            current = -1;
            emit finished(copied, errors);
            return;
        }
    const Item &item = items.at(current);
    emit progress(current, int(items.size()), QFileInfo(pulling ? item.remote : item.local).fileName());
    QStringList arguments;
    process->setStandardOutputFile(QString());
    if (!pulling)
        {
            process->setProcessChannelMode(QProcess::MergedChannels);
            arguments = pushArguments(serialNow, item.local, item.remote);
        }
    else if (accessNow == Access::Shell)
        {
            process->setProcessChannelMode(QProcess::MergedChannels);
            arguments = pullArguments(serialNow, item.remote, item.local);
        }
    else
        {
            //the bytes into the file, adb's own complaints apart
            process->setProcessChannelMode(QProcess::SeparateChannels);
            process->setStandardOutputFile(item.local, QIODevice::Truncate);
            arguments = catArguments(serialNow, item.remote, accessNow, packageNow);
        }
    qCInfo(lcAdb).noquote() << "adb" << arguments.join(' ');
    process->start(binary, arguments);
}

void FileTransfer::itemDone(int exitCode, bool failedToStart)
{
    if (current < 0)
        {
            return;
        }
    const Item &item = items.at(current);
    const QString name = QFileInfo(pulling ? item.remote : item.local).fileName();
    const bool throughCat = pulling && accessNow != Access::Shell;
    QString error;
    if (failedToStart)
        {
            error = tr("adb did not start: %1").arg(process->errorString());
        }
    else if (throughCat)
        {
            //no exit code from the device through exec-out: the size tells whether all came
            const QString said = QString::fromUtf8(process->readAllStandardError()).trimmed();
            const qint64 got = QFileInfo(item.local).size();
            if (exitCode != 0)
                {
                    error = adbError(said, exitCode);
                }
            else if (item.size >= 0 && got != item.size)
                {
                    error = got == 0 ? tr("nothing came (the app or root can't read it?)")
                                     : tr("%1 of %2 bytes came").arg(got).arg(item.size);
                }
        }
    else if (exitCode != 0)
        {
            error = adbError(QString::fromUtf8(process->readAll()), exitCode);
        }
    //adb pull stopped (cancel): it had no time to remove what it had written
    const bool cut = pulling && exitCode < 0 && !failedToStart;
    if (error.isEmpty())
        {
            ++copied;
        }
    else
        {
            errors << name + ": " + error;
            if (throughCat)
                {
                    QFile::remove(item.local);
                }
            else if (cut)
                {
                    removeCut(item.local);
                }
        }
    //the next one once this process is done with
    QMetaObject::invokeMethod(this, &FileTransfer::next, Qt::QueuedConnection);
}
