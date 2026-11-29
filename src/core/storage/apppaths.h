/* Author: Yuriy Kuzin
 * Where the program keeps its files.
 */
#ifndef APPPATHS_H
#define APPPATHS_H

#include <QString>
#include <QStringList>

namespace AppPaths {

//filters_list, exec_history, chart_rules.json and the settings (ini/androidprocmon.ini)
//<generic config location>/<application name>:
//Linux ~/.config/androidprocmon, macOS ~/Library/Preferences/androidprocmon,
//Windows C:/Users/<user>/AppData/Local/androidprocmon
QString configDir();

//root of csv logs and saved charts, ends with '/': the "statsDir" setting, else defaultStatsDir()
QString statsDir();
//~/androidprocmon/stats/ (Windows: C:/Users/<user>/...), ends with '/'
QString defaultStatsDir();
//the folder of one run of the program (its csv logs and saved charts), ends with '/'
QString sessionDir(const QString &session);

//programs the user had downloaded (Android platform-tools) - <generic data location>/<application name>:
//Linux ~/.local/share/androidprocmon, macOS ~/Library/Application Support/androidprocmon,
//Windows C:/Users/<user>/AppData/Local/androidprocmon
QString dataDir();

//files that used to be kept next to the program on Windows (relative to the config folder)
QStringList configFiles();

//copies configFiles() from oldDir into newDir where newDir has none of its own yet;
//return: the files copied (relative names)
QStringList migrateConfig(const QString &oldDir, const QString &newDir);

} // namespace AppPaths

#endif // APPPATHS_H
