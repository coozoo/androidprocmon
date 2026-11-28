/* Author: Yuriy Kuzin
 */
#include "apppaths.h"

#include <QCoreApplication>
#include <QDir>
#include <QStandardPaths>

namespace AppPaths {

QString configDir()
{
#ifdef Q_OS_WIN
    return qApp->applicationDirPath();
#else
    return QStandardPaths::standardLocations(QStandardPaths::ConfigLocation)[0] + "/" + qAppName();
#endif
}

QString statsDir()
{
#ifdef Q_OS_WIN
    return qApp->applicationDirPath() + "/stats/";
#else
    return QDir::home().absolutePath() + "/androidprocmon/stats/";
#endif
}

} // namespace AppPaths
