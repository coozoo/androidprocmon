/* Author: Yuriy Kuzin
 */
#include "textfile.h"

#include "apmlog.h"
#include <QFile>
#include <QSaveFile>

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

bool save(const QString &path, const QByteArray &data, QString *error, QIODevice::OpenMode mode)
{
    QSaveFile file(path);
    //commit() reports what write() and the flush met (a full disk); the file is replaced only then
    if (!file.open(QIODevice::WriteOnly | mode) || file.write(data) != data.size() || !file.commit())
        {
            if (error)
                {
                    *error = file.errorString();
                }
            file.cancelWriting();
            return false;
        }
    return true;
}

bool rewrite(const QString &path, const QString &text)
{
    QString error;
    if (!save(path, (text + "\n").toUtf8(), &error))
        {
            qCWarning(lcStorage).noquote() << "unable to write" << path + ":" << error;
            return false;
        }
    return true;
}

bool appendLine(const QString &path, const QString &text)
{
    QFile outFile(path);
    const QByteArray line = (text + "\n").toUtf8();
    if (!outFile.open(QIODevice::WriteOnly | QIODevice::Append) || outFile.write(line) != line.size() || !outFile.flush())
        {
            qCWarning(lcStorage).noquote() << "unable to append to" << path + ":" << outFile.errorString();
            return false;
        }
    return true;
}

} // namespace TextFile
