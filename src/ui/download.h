/* Author: Yuriy Kuzin
 * Downloads a file with progress, a way to stop, and a check of its checksum.
 */
#ifndef DOWNLOAD_H
#define DOWNLOAD_H

#include <QByteArray>
#include <QCryptographicHash>
#include <QString>
#include <QUrl>

class QWidget;

// Shared by the updater (a new release from GitHub) and the Android platform-tools (from Google).
namespace Download
{
enum class Result
{
    Done,
    Stopped,     // by the user
    Failed,      // the network, or the file could not be written: why in error
    WrongFile,   // its size or checksum is not the one stated
};

// Downloads url into path, with a progress dialog on parent (title, label) that can stop it.
// size and sum (hex, of algorithm) are checked where given (size > 0, sum not empty).
// The file is left only when Done.
Result toFile(QWidget *parent, const QString &title, const QString &label, const QUrl &url,
              const QString &path, qint64 size, QCryptographicHash::Algorithm algorithm,
              const QByteArray &sum, QString *error);
}

#endif // DOWNLOAD_H
