/* Author: Yuriy Kuzin
 */
#include "appactions.h"
#include "apmlog.h"
#include "shellquote.h"

#include <QCoreApplication>
#include <QRegularExpression>

namespace AppActions {

QStringList installArguments(const QString &serial, const QString &apk, bool allowDowngrade)
{
    QStringList arguments{"-s", serial, "install", "-r"};
    if (allowDowngrade)
        {
            arguments << "-d";
        }
    return arguments << apk;
}

InstallResult interpretInstall(const QString &output, int exitCode)
{
    InstallResult result;
    //"Success" on its own line; adb before 1.0.40 ends with 0 after a failure too
    static const QRegularExpression success("^Success\\s*$", QRegularExpression::MultilineOption);
    static const QRegularExpression failure("Failure \\[([A-Z_]+)(?::?\\s*([^\\]]*))?\\]");
    const QRegularExpressionMatch failed = failure.match(output);
    if (!failed.hasMatch() && success.match(output).hasMatch())
        {
            result.ok = true;
            return result;
        }
    result.code = failed.captured(1);
    const QString detail = failed.captured(2).trimmed();
    static const QList<QPair<QString, const char *>> hints{
        {"INSTALL_FAILED_VERSION_DOWNGRADE", QT_TRANSLATE_NOOP("AppActions", "A newer version of the app is installed.")},
        {"INSTALL_FAILED_UPDATE_INCOMPATIBLE", QT_TRANSLATE_NOOP("AppActions", "The installed app is signed with another key: uninstall it first (its data goes with it).")},
        {"INSTALL_PARSE_FAILED_INCONSISTENT_CERTIFICATES", QT_TRANSLATE_NOOP("AppActions", "The installed app is signed with another key: uninstall it first (its data goes with it).")},
        {"INSTALL_FAILED_ALREADY_EXISTS", QT_TRANSLATE_NOOP("AppActions", "The app is installed already.")},
        {"INSTALL_FAILED_INSUFFICIENT_STORAGE", QT_TRANSLATE_NOOP("AppActions", "Not enough free space on the device.")},
        {"INSTALL_FAILED_OLDER_SDK", QT_TRANSLATE_NOOP("AppActions", "The app needs a newer Android.")},
        {"INSTALL_FAILED_NO_MATCHING_ABIS", QT_TRANSLATE_NOOP("AppActions", "The app is built for another processor (ABI).")},
        {"INSTALL_FAILED_TEST_ONLY", QT_TRANSLATE_NOOP("AppActions", "A test-only build (android:testOnly): it installs only with adb install -t.")},
        {"INSTALL_FAILED_USER_RESTRICTED", QT_TRANSLATE_NOOP("AppActions", "The phone refused: allow installing over USB in its developer options (Xiaomi: \"Install via USB\"), or confirm on the screen.")},
        {"INSTALL_FAILED_VERIFICATION_FAILURE", QT_TRANSLATE_NOOP("AppActions", "Play Protect (or another verifier) refused the app.")},
        {"INSTALL_PARSE_FAILED_NO_CERTIFICATES", QT_TRANSLATE_NOOP("AppActions", "The APK is not signed.")},
        {"INSTALL_PARSE_FAILED_NOT_APK", QT_TRANSLATE_NOOP("AppActions", "Not an APK.")},
        {"INSTALL_FAILED_INVALID_APK", QT_TRANSLATE_NOOP("AppActions", "The APK is damaged or incomplete.")},
        {"INSTALL_FAILED_MISSING_SPLIT", QT_TRANSLATE_NOOP("AppActions", "The app comes in several APKs (splits): this is only one of them.")},
    };
    for (const auto &hint : hints)
        {
            if (hint.first == result.code)
                {
                    result.message = QCoreApplication::translate("AppActions", hint.second);
                    break;
                }
        }
    if (result.message.isEmpty())
        {
            //Android's own words, or adb's ("adb: failed to stat x.apk: No such file or directory")
            const QString said = !detail.isEmpty() ? detail : output.trimmed().right(300);
            result.message = said.isEmpty() ? QCoreApplication::translate("AppActions", "adb ended with code %1").arg(exitCode) : said;
        }
    else if (!detail.isEmpty())
        {
            result.message += " (" + detail + ")";
        }
    return result;
}

QString userPackagesCommand()
{
    return "pm list packages -3";
}

QString installedPackagesCommand()
{
    return "pm list packages";
}

QSet<QString> parsePackages(const QString &output)
{
    QSet<QString> packages;
    for (const QString &line : output.split('\n'))
        {
            const QString text = line.trimmed();
            if (text.startsWith("package:"))
                {
                    //"package:com.example.app" (with -U " uid:10180" after it)
                    packages.insert(text.mid(8).section(' ', 0, 0));
                }
        }
    return packages;
}

QString uninstallCommand(const QString &package)
{
    return "pm uninstall " + Shell::quote(package);
}

QString uninstallSystemCommand(const QString &package)
{
    return "pm uninstall --user 0 " + Shell::quote(package);
}

QString restoreCommand(const QString &package)
{
    return "cmd package install-existing " + Shell::quote(package);
}

namespace {
const char kInstalledMarker[] = "__APM_INSTALLED__";
}

QString removedSystemPackagesCommand()
{
    return QString("pm list packages -s -u; echo %1; pm list packages -s").arg(kInstalledMarker);
}

QStringList parseRemovedSystemPackages(const QString &output)
{
    const int at = int(output.indexOf(kInstalledMarker));
    if (at < 0)
        {
            return {};
        }
    const QSet<QString> installed = parsePackages(output.mid(at + int(qstrlen(kInstalledMarker))));
    QStringList removed;
    for (const QString &package : parsePackages(output.left(at)))
        {
            if (!installed.contains(package))
                {
                    removed << package;
                }
        }
    removed.sort();
    return removed;
}

} // namespace AppActions

AppInstaller::AppInstaller(QObject *parent) : QObject(parent)
{
    process = new QProcess(this);
    process->setProcessChannelMode(QProcess::MergedChannels);
    connect(process, &QProcess::finished, this, [this](int exitCode)
    {
        emit finished(current, AppActions::interpretInstall(QString::fromUtf8(process->readAll()), exitCode));
    });
    connect(process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error)
    {
        if (error == QProcess::FailedToStart)
            {
                AppActions::InstallResult result;
                result.message = tr("adb did not start: %1").arg(process->errorString());
                emit finished(current, result);
            }
    });
}

AppInstaller::~AppInstaller()
{
    //the install goes on on the device or not: nobody is told anymore (adb stopped here, not left to be killed with this object)
    process->disconnect(this);
    process->kill();
    process->waitForFinished(2000);
}

void AppInstaller::install(const QString &adbBinary, const QString &serial, const QString &apk, bool allowDowngrade)
{
    if (isRunning())
        {
            return;
        }
    current = apk;
    const QStringList arguments = AppActions::installArguments(serial, apk, allowDowngrade);
    qCInfo(lcAdb).noquote() << "adb" << arguments.join(' ');
    process->start(adbBinary, arguments);
}
