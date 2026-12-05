/* Author: Yuriy Kuzin
 * Small text files: history, filters; saved views.
 */
#ifndef TEXTFILE_H
#define TEXTFILE_H

#include <QByteArray>
#include <QIODevice>
#include <QString>

namespace TextFile {

//whole file contents or empty when it doesn't exist
QString read(const QString &path);
//the whole file at once (a temporary file renamed over it, the old one stays when that fails);
//false and why in error when it could not be written (a full disk too, not only a folder that can't be opened).
//mode: QIODevice::Text for the system's line ends
bool save(const QString &path, const QByteArray &data, QString *error = nullptr, QIODevice::OpenMode mode = {});
//replace file contents with text and a newline; false (and a warning in the log) when it could not
bool rewrite(const QString &path, const QString &text);
//append text and a newline; false (and a warning in the log) when it could not
bool appendLine(const QString &path, const QString &text);

} // namespace TextFile

#endif // TEXTFILE_H
