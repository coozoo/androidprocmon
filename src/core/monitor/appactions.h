/* Author: Yuriy Kuzin
 * Apps on the device: installing an APK from this computer, uninstalling (a system app for the user, and
 * back), the list of the apps the user
 * installed, and what adb's answers mean.
 */
#ifndef APPACTIONS_H
#define APPACTIONS_H

#include <QObject>
#include <QProcess>
#include <QSet>
#include <QStringList>

namespace AppActions {

struct InstallResult
{
    bool ok = false;
    //Android's reason ("INSTALL_FAILED_VERSION_DOWNGRADE"), empty when it gave none
    QString code;
    //what to tell: the reason in words, and what can be done
    QString message;
    //an older version than the one installed: it goes in with "-d"
    bool downgrade() const { return code == "INSTALL_FAILED_VERSION_DOWNGRADE"; }
};

//adb's arguments; -r keeps the app's data when it is installed already, -d lets an older version in
QStringList installArguments(const QString &serial, const QString &apk, bool allowDowngrade);
InstallResult interpretInstall(const QString &output, int exitCode);
//"pm list packages -3": the apps the user installed
QString userPackagesCommand();
//"pm list packages": the apps installed for the phone's user, the system's too (dumpsys diskstats names an
//uninstalled app until Android counts the sizes again)
QString installedPackagesCommand();
QSet<QString> parsePackages(const QString &output);
QString uninstallCommand(const QString &package);
//a part of the system: removed for the phone's user (pm uninstall --user 0), its copy in the system stays
//and it can be put back (restoreCommand); its data goes
QString uninstallSystemCommand(const QString &package);
//a system app removed for the user back (cmd package install-existing, Android 7 and newer)
QString restoreCommand(const QString &package);
//the system's packages, also the removed ones, then the installed ones (parseRemovedSystemPackages)
QString removedSystemPackagesCommand();
//the system apps that were removed for the user, sorted
QStringList parseRemovedSystemPackages(const QString &output);

} // namespace AppActions

//adb install: an APK can take a minute to copy and check, nothing waits for it
class AppInstaller : public QObject
{
    Q_OBJECT
public:
    explicit AppInstaller(QObject *parent = nullptr);
    ~AppInstaller();
    bool isRunning() const { return process->state() != QProcess::NotRunning; }
    void install(const QString &adbBinary, const QString &serial, const QString &apk, bool allowDowngrade);

signals:
    void finished(const QString &apk, const AppActions::InstallResult &result);

private:
    QProcess *process;
    QString current;
};

#endif // APPACTIONS_H
