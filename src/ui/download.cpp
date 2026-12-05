/* Author: Yuriy Kuzin
 */
#include "download.h"

#include <QCoreApplication>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProgressDialog>
#include <QWidget>

Download::Result Download::toFile(QWidget *parent, const QString &title, const QString &label, const QUrl &url,
                                  const QString &path, qint64 size, QCryptographicHash::Algorithm algorithm,
                                  const QByteArray &sum, QString *error)
{
    //something to tell a whole file by: its checksum or at least its size
    if (sum.isEmpty() && size <= 0)
        {
            *error = QCoreApplication::translate("Updater", "Neither the size nor a checksum of %1 is known: it can't be checked").arg(url.fileName());
            return Result::Failed;
        }
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        {
            *error = QCoreApplication::translate("Updater", "Could not write %1: %2").arg(path, file.errorString());
            return Result::Failed;
        }
    QNetworkAccessManager network;
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("androidprocmon"));
    // GitHub hands the file over from elsewhere
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(60000);
    QNetworkReply *reply = network.get(request);
    QCryptographicHash hash(algorithm);
    QProgressDialog progress(label, QCoreApplication::translate("Updater", "Stop"), 0, 1000, parent);
    progress.setWindowTitle(title);
    progress.setWindowModality(Qt::WindowModal);
    progress.setMinimumDuration(0);
    // a full disk: the download stops there rather than ending as a file that is short
    QString writeError;
    const auto save = [&](const QByteArray &chunk)
    {
        hash.addData(chunk);
        if (writeError.isEmpty() && file.write(chunk) != chunk.size())
            {
                writeError = QCoreApplication::translate("Updater", "Could not write %1: %2").arg(path, file.errorString());
                reply->abort();
            }
    };
    QObject::connect(reply, &QNetworkReply::readyRead, reply, [&]() { save(reply->readAll()); });
    QObject::connect(reply, &QNetworkReply::downloadProgress, &progress, [&](qint64 received, qint64 total)
    {
        const qint64 whole = total > 0 ? total : size;
        progress.setValue(whole > 0 ? int(1000 * received / whole) : 0);
    });
    // Qt 6.2 ends a stalled download with the same error as Stop: told apart by who stopped it
    bool stoppedByHand = false;
    QObject::connect(&progress, &QProgressDialog::canceled, reply, [&]()
    {
        stoppedByHand = true;
        reply->abort();
    });
    QEventLoop loop;
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    loop.exec();
    save(reply->readAll());
    if (writeError.isEmpty() && !file.flush())
        {
            writeError = QCoreApplication::translate("Updater", "Could not write %1: %2").arg(path, file.errorString());
        }
    file.close();
    progress.reset();
    const bool stopped = stoppedByHand && writeError.isEmpty() && reply->error() == QNetworkReply::OperationCanceledError;
    const QString why = !writeError.isEmpty() ? writeError
                        : reply->error() == QNetworkReply::NoError ? QString()
                        : reply->error() == QNetworkReply::OperationCanceledError
                        ? QCoreApplication::translate("Updater", "nothing came for a minute")
                        : reply->errorString();
    reply->deleteLater();
    if (stopped || !why.isEmpty())
        {
            QFile::remove(path);
            *error = why;
            return stopped ? Result::Stopped : Result::Failed;
        }
    // the same file as the one stated, whole
    if ((!sum.isEmpty() && hash.result().toHex() != sum.toLower()) || (size > 0 && QFileInfo(path).size() != size))
        {
            QFile::remove(path);
            return Result::WrongFile;
        }
    return Result::Done;
}
