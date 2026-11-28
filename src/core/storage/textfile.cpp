/* Author: Yuriy Kuzin
 */
#include "textfile.h"

#include <QFile>
#include <QTextStream>

namespace TextFile {

QString read(const QString &path)
{
    QFile file(path);
    if (!file.exists() || !file.open(QIODevice::ReadOnly))
        {
            return "";
        }
    QString filetext = file.readAll();
    file.close();
    return filetext;
}

void rewrite(const QString &path, const QString &text)
{
    QFile outFile(path);
    if (!outFile.open(QIODevice::WriteOnly))
        {
            return;
        }
    QTextStream textStream(&outFile);
    textStream << text << Qt::endl;
    outFile.close();
}

void appendLine(const QString &path, const QString &text)
{
    QFile outFile(path);
    if (!outFile.open(QIODevice::WriteOnly | QIODevice::Append))
        {
            return;
        }
    QTextStream textStream(&outFile);
    textStream << text << Qt::endl;
    outFile.close();
}

} // namespace TextFile
