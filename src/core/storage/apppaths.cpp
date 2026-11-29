/* Author: Yuriy Kuzin
 */
#include "apppaths.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>

namespace AppPaths {

QString configDir()
{
    return QStandardPaths::standardLocations(QStandardPaths::GenericConfigLocation)[0] + "/" + qAppName();
}

QString dataDir()
{
    return QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation)[0] + "/" + qAppName();
}

QString statsDir()
{
    return QDir::home().absolutePath() + "/androidprocmon/stats/";
}

QStringList configFiles()
{
    return {"filters_list", "exec_history", "chart_rules.json", "ini/androidprocmon.ini"};
}

QStringList migrateConfig(const QString &oldDir, const QString &newDir)
{
    QStringList copied;
    if (QDir(oldDir).absolutePath() == QDir(newDir).absolutePath())
        {
            return copied;
        }
    for (const QString &name : configFiles())
        {
            const QString from = oldDir + "/" + name;
            const QString to = newDir + "/" + name;
            if (QFileInfo::exists(from) && !QFileInfo::exists(to))
                {
                    QDir().mkpath(QFileInfo(to).absolutePath());
                    if (QFile::copy(from, to))
                        {
                            //a copy of a read-only file stays read-only, these are written to
                            QFile(to).setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ReadUser | QFile::WriteUser);
                            copied << name;
                        }
                }
        }
    return copied;
}

} // namespace AppPaths
