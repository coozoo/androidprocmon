/* Author: Yuriy Kuzin
 */
#include "remotefiles.h"

#include <QCoreApplication>
#include <QHash>
#include "shellquote.h"

namespace RemoteFiles {

namespace {
const char kListed[] = "__APM_LS__";
const char kNoFolder[] = "__APM_NODIR__";
const char kUnreadable[] = "__APM_UNREADABLE__";
const char kLink[] = "__APM_LINK__";
const char kEnd[] = "__APM_END__";
const char kExitCode[] = "__APM_RC__";
const char kRunAs[] = "__APM_RUNAS__";

//"/system/bin/sh: cd: /x: No such file or directory" -> "No such file or directory"
QString shellWords(const QString &line)
{
    const int at = line.lastIndexOf(": ");
    return at < 0 ? line.trimmed() : line.mid(at + 2).trimmed();
}
}

QString normalize(const QString &path)
{
    QStringList parts;
    for (const QString &part : path.split('/', Qt::SkipEmptyParts))
        {
            if (part == "..")
                {
                    if (!parts.isEmpty())
                        {
                            parts.removeLast();
                        }
                }
            else if (part != ".")
                {
                    parts << part;
                }
        }
    return "/" + parts.join('/');
}

QString parent(const QString &path)
{
    return normalize(normalize(path) + "/..");
}

QString join(const QString &folder, const QString &name)
{
    const QString base = normalize(folder);
    return base == "/" ? "/" + name : base + "/" + name;
}

bool isValidName(const QString &name)
{
    return !name.isEmpty() && name != "." && name != ".." && !name.contains('/') && !name.contains('\n')
           && !name.contains(QChar(0));
}

/* one stat for the whole folder (no process per file: /system/bin has hundreds), then the links: where they
 * point and whether that is a folder. In a folder that can't be read the globs stay as they are and stat
 * finds nothing. Hidden files too; mksh's .* has no . and .. (other shells' have, the parser drops them).
 */
QString listCommand(const QString &path)
{
    return QString("cd %1 2>&1 || { echo %2; exit 0; }; echo %3; [ -r . ] || echo %4; "
                   "stat -c '%F|%s|%Y|%A|%U|%G|%n' -- .* * 2>/dev/null; "
                   "for f in .* *; do if [ -L \"$f\" ]; then if [ -d \"$f\" ]; then echo '%5 d'; else echo '%5 f'; fi; "
                   "readlink \"$f\"; echo \"$f\"; fi; done; echo %6")
        .arg(Shell::quote(normalize(path)), kNoFolder, kListed, kUnreadable, kLink, kEnd);
}

Listing parseListing(const QString &path, const QString &output)
{
    Listing listing;
    listing.path = normalize(path);
    QStringList lines = output.split('\n');
    for (QString &line : lines)
        {
            if (line.endsWith('\r'))
                {
                    line.chop(1);
                }
        }
    int at = 0;
    if (at < lines.size() && lines.at(at) == kRunAs)
        {
            listing.asApp = true;
            ++at;
        }
    const int listed = lines.indexOf(kListed, at);
    if (listed < 0)
        {
            //cd's words before the marker; without the marker adb's own (the device gone, adb failing), said whole
            const bool cdFailed = lines.indexOf(kNoFolder, at) >= 0;
            QStringList said;
            for (int i = at; i < lines.size() && lines.at(i) != kNoFolder; ++i)
                {
                    if (!lines.at(i).trimmed().isEmpty())
                        {
                            said << lines.at(i);
                        }
                }
            if (said.isEmpty())
                {
                    listing.error = QCoreApplication::translate("RemoteFiles", "No answer from the device");
                }
            else
                {
                    listing.error = cdFailed ? shellWords(said.last()) : said.last().trimmed();
                }
            return listing;
        }
    QHash<QString, int> byName;
    int i = listed + 1;
    for (; i < lines.size(); ++i)
        {
            const QString &line = lines.at(i);
            if (line == kEnd || line.startsWith(kLink))
                {
                    break;
                }
            if (line == kUnreadable)
                {
                    listing.unreadable = true;
                    continue;
                }
            //the name is last: it may have '|' in it
            const QStringList fields = line.split('|');
            if (fields.size() < 7)
                {
                    continue;
                }
            Entry entry;
            entry.type = fields.at(0);
            bool sizeOk = false;
            entry.size = fields.at(1).toLongLong(&sizeOk);
            if (!sizeOk)
                {
                    continue;
                }
            entry.modified = fields.at(2).toLongLong();
            entry.mode = fields.at(3);
            entry.owner = fields.at(4);
            entry.group = fields.at(5);
            entry.name = fields.mid(6).join('|');
            if (entry.name == "." || entry.name == ".." || entry.name.isEmpty())
                {
                    continue;
                }
            entry.dir = entry.type == "directory";
            entry.link = entry.type == "symbolic link";
            byName.insert(entry.name, int(listing.entries.size()));
            listing.entries << entry;
        }
    //links: "__APM_LINK__ d" (or f), the target, the name
    for (; i + 2 < lines.size(); ++i)
        {
            if (!lines.at(i).startsWith(kLink))
                {
                    continue;
                }
            const auto found = byName.constFind(lines.at(i + 2));
            if (found != byName.constEnd())
                {
                    Entry &entry = listing.entries[found.value()];
                    entry.link = true;
                    entry.dir = lines.at(i).endsWith(" d");
                    entry.target = lines.at(i + 1);
                }
            i += 2;
        }
    return listing;
}

QString removeCommand(const QStringList &paths)
{
    QStringList quoted;
    for (const QString &path : paths)
        {
            const QString normalized = normalize(path);
            if (normalized == "/")
                {
                    return QString();
                }
            quoted << Shell::quote(normalized);
        }
    if (quoted.isEmpty())
        {
            return QString();
        }
    return QString("rm -rf -- %1 2>&1; echo %2 $?").arg(quoted.join(' '), kExitCode);
}

QString renameCommand(const QString &from, const QString &to)
{
    return QString("mv -- %1 %2 2>&1; echo %3 $?").arg(Shell::quote(normalize(from)), Shell::quote(normalize(to)), kExitCode);
}

QString makeFolderCommand(const QString &path)
{
    return QString("mkdir -- %1 2>&1; echo %2 $?").arg(Shell::quote(normalize(path)), kExitCode);
}

QString commandError(const QString &output)
{
    QStringList said;
    for (QString line : output.split('\n'))
        {
            if (line.endsWith('\r'))
                {
                    line.chop(1);
                }
            if (line.startsWith(kExitCode))
                {
                    const QString code = line.mid(int(qstrlen(kExitCode))).trimmed();
                    if (code == "0")
                        {
                            return QString();
                        }
                    return said.isEmpty() ? QCoreApplication::translate("RemoteFiles", "It ended with code %1").arg(code) : shellWords(said.last());
                }
            if (line != kRunAs && !line.trimmed().isEmpty())
                {
                    said << line;
                }
        }
    return said.isEmpty() ? QCoreApplication::translate("RemoteFiles", "No answer from the device") : said.last().trimmed();
}

} // namespace RemoteFiles
