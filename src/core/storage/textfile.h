/* Author: Yuriy Kuzin
 * Small text files: history, filters.
 */
#ifndef TEXTFILE_H
#define TEXTFILE_H

#include <QString>

namespace TextFile {

//whole file contents or empty when it doesn't exist
QString read(const QString &path);
//replace file contents with text and a newline
void rewrite(const QString &path, const QString &text);
//append text and a newline
void appendLine(const QString &path, const QString &text);

} // namespace TextFile

#endif // TEXTFILE_H
