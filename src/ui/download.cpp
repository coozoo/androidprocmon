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
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        {
            *error = QCoreApplication::translate("Updater", "Could not write %1: %2").arg(path, file.errorString());
            return Failed;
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
    QObject::connect(reply, &QNetworkReply::readyRead, reply, [&]()
    {
        const QByteArray chunk = reply->readAll();
        hash.addData(chunk);
        file.write(chunk);
    });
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
    const QByteArray rest = reply->readAll();
    hash.addData(rest);
    file.write(rest);
    file.close();
    progress.reset();
    const bool stopped = stoppedByHand && reply->error() == QNetworkReply::OperationCanceledError;
    const QString why = reply->error() == QNetworkReply::NoError ? QString()
                        : reply->error() == QNetworkReply::OperationCanceledError
                        ? QCoreApplication::translate("Updater", "nothing came for a minute")
                        : reply->errorString();
    reply->deleteLater();
    if (stopped || !why.isEmpty())
        {
            QFile::remove(path);
            *error = why;
            return stopped ? Stopped : Failed;
        }
    // the same file as the one stated, whole
    if ((!sum.isEmpty() && hash.result().toHex() != sum.toLower()) || (size > 0 && QFileInfo(path).size() != size))
        {
            QFile::remove(path);
            return WrongFile;
        }
    return Done;
}
