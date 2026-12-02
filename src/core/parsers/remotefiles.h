/* Author: Yuriy Kuzin
 * The device's folders for the file browser: what is in a folder (one stat for all of it), and the commands that
 * delete, rename and make folders. Names are the device's (any character but '/' and the line end); they reach
 * the shell only quoted.
 */
#ifndef REMOTEFILES_H
#define REMOTEFILES_H

#include <QList>
#include <QString>
#include <QStringList>

namespace RemoteFiles {

struct Entry
{
    QString name;
    QString type;         //stat's words: "directory", "regular file", "regular empty file", "symbolic link"...
    bool dir = false;     //a folder, or a link to one: it can be opened
    bool link = false;
    QString target;       //where a link points
    qint64 size = -1;
    qint64 modified = 0;  //seconds since 1970
    QString mode;         //"drwxrwx--x"
    QString owner, group;
};

struct Listing
{
    QString path;
    QString error;        //the folder could not be opened: the shell's words ("No such file or directory"...)
    bool unreadable = false;  //opened, but its names can't be read (Permission denied)
    bool asApp = false;       //read as the app (run-as)
    QList<Entry> entries;
};

//"/sdcard/./a//b/../c/" -> "/sdcard/a/c"; "" and relative paths start at "/"
QString normalize(const QString &path);
QString parent(const QString &path);
QString join(const QString &folder, const QString &name);
//a file name as typed for rename / new folder: not empty, no '/', not "." or ".."
bool isValidName(const QString &name);

QString listCommand(const QString &path);
Listing parseListing(const QString &path, const QString &output);

//the command ends with "__APM_RC__ <exit code>" after its own output
QString removeCommand(const QStringList &paths);
QString renameCommand(const QString &from, const QString &to);
QString makeFolderCommand(const QString &path);
//what a command's output says: empty when it went fine, else the shell's words
QString commandError(const QString &output);

} // namespace RemoteFiles

#endif // REMOTEFILES_H
