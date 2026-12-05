/* Author: Yuriy Kuzin
 */
#include "updater.h"
#include "download.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMessageBox>
#include <QSettings>
#include <QWidget>

#include <cstdio>

namespace
{
const char kAppImageEnding[] = "-x86_64.AppImage";
const char kInstallerEnding[] = "_WIN64_setup.exe";
// where the installer notes itself, by whom it was installed: the user alone or everyone
const char kUninstallKey[] = "Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\androidprocmon";

#ifdef Q_OS_WIN
// The installer's note about this copy, when it is the one installed here: "CurrentUser" or
// "AllUsers"; empty when the program came some other way (the zip).
QString installMode()
{
    const QString here = QDir::cleanPath(QCoreApplication::applicationDirPath());
    for (const char *root : {"HKEY_CURRENT_USER", "HKEY_LOCAL_MACHINE"})
        {
            const QSettings entry(QString("%1\\%2").arg(QLatin1String(root), QLatin1String(kUninstallKey)),
                                  QSettings::Registry64Format);
            const QString location = QDir::cleanPath(QDir::fromNativeSeparators(entry.value("InstallLocation").toString()));
            if (!location.isEmpty() && location.compare(here, Qt::CaseInsensitive) == 0)
                {
                    return entry.value("InstallMode").toString();
                }
        }
    return QString();
}
#endif
}

Updater::Kind Updater::kind()
{
#ifdef Q_OS_WIN
    return installMode().isEmpty() ? Kind::Other : Kind::WindowsInstaller;
#elif defined(Q_OS_LINUX)
    // the AppImage runtime tells where the file it runs from is
    return qEnvironmentVariableIsEmpty("APPIMAGE") ? Kind::Other : Kind::AppImage;
#else
    return Kind::Other;
#endif
}

const ReleaseCheck::Asset *Updater::assetFor(const ReleaseCheck::Release &release)
{
    switch (kind())
        {
        case Kind::AppImage:
            return release.assetEndingWith(kAppImageEnding);
        case Kind::WindowsInstaller:
            return release.assetEndingWith(kInstallerEnding);
        case Kind::Other:
            break;
        }
    return nullptr;
}

Updater::Next Updater::prepare(QWidget *parent, const ReleaseCheck::Release &release)
{
    const ReleaseCheck::Asset *asset = assetFor(release);
    if (!asset)
        {
            return Next();
        }
    const QString title = QCoreApplication::translate("Updater", "Update");
    const auto fail = [parent, title](const QString &why)
    {
        QMessageBox::warning(parent, title, why);
        return Next();
    };

    // the AppImage beside the one running (renamed over it at the end: the same disk),
    // the installer among the temporary files
    QString target;
    QString download;
    if (kind() == Kind::AppImage)
        {
            target = qEnvironmentVariable("APPIMAGE");
            const QFileInfo current(target);
            if (!QFileInfo(current.absolutePath()).isWritable())
                {
                    return fail(QCoreApplication::translate("Updater", "%1 cannot be changed here. Download the new version "
                                                            "from the release page instead.").arg(current.absolutePath()));
                }
            download = current.absolutePath() + "/." + current.fileName() + ".update";
        }
    else
        {
            download = QDir::temp().filePath(asset->name);
            target = download;
        }

    QString error;
    switch (Download::toFile(parent, title, QCoreApplication::translate("Updater", "Downloading %1...").arg(asset->name),
                             asset->url, download, asset->size, QCryptographicHash::Sha256, asset->sha256, &error))
        {
        case Download::Result::Done:
            break;
        case Download::Result::Stopped:
            return Next();
        case Download::Result::Failed:
            return fail(QCoreApplication::translate("Updater", "The download failed: %1").arg(error));
        case Download::Result::WrongFile:
            return fail(QCoreApplication::translate("Updater", "The downloaded file is not the one released (its checksum "
                                                    "differs), so it was thrown away. Try again later, or take it from "
                                                    "the release page."));
        }

    Next next;
    next.program = target;
    if (kind() == Kind::AppImage)
        {
            QFile::setPermissions(download, QFile::permissions(target) | QFile::ExeOwner | QFile::ExeGroup | QFile::ExeOther);
            // in one step: the old file stays whole for the program still running from it
            if (std::rename(QFile::encodeName(download).constData(), QFile::encodeName(target).constData()) != 0)
                {
                    QFile::remove(download);
                    return fail(QCoreApplication::translate("Updater", "Could not put the new version in place of %1.")
                                .arg(target));
                }
            return next;
        }
#ifdef Q_OS_WIN
    // installed for the user alone: quietly, and the new version started at the end; for everyone
    // Windows asks for an administrator anyway, so the installer shows its pages
    if (installMode() == QLatin1String("CurrentUser"))
        {
            next.arguments = QStringList{"/S", "/CurrentUser", "/RESTART"};
        }
    else
        {
            next.arguments = QStringList{"/AllUsers"};
        }
#endif
    return next;
}
