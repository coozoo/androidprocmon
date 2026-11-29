/* AppPaths: where files are kept, and moving the Windows config away from the program folder */
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include "apppaths.h"

namespace {
void writeFile(const QString &path, const QByteArray &data)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(data);
}
QByteArray readFile(const QString &path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("<missing>");
}
}

class TestAppPaths : public QObject
{
    Q_OBJECT
    QTemporaryDir settingsDir;
private slots:
    // the settings of this test in a folder of its own, not the user's
    void initTestCase()
    {
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir.path());
        QSettings().remove("statsDir");
    }

    // the data folder chosen in Settings, else the default; a run's folder in it
    void statsDirFromSettings()
    {
        QCOMPARE(AppPaths::statsDir(), AppPaths::defaultStatsDir());
        QSettings().setValue("statsDir", "/data/apm/");
        QCOMPARE(AppPaths::statsDir(), QString("/data/apm/"));
        QSettings().setValue("statsDir", "/data//apm");
        QCOMPARE(AppPaths::statsDir(), QString("/data/apm/"));
        QCOMPARE(AppPaths::sessionDir("29.11.2026_10.00.00.000"), QString("/data/apm/29.11.2026_10.00.00.000/"));
        QSettings().setValue("statsDir", "  ");
        QCOMPARE(AppPaths::statsDir(), AppPaths::defaultStatsDir());
        QSettings().remove("statsDir");
    }

    // Linux and macOS keep the folders older versions used
    void unixPathsUnchanged()
    {
#ifndef Q_OS_WIN
        // the expression older versions used (qAppName() is the executable's name: androidprocmon in the program)
        QCOMPARE(AppPaths::configDir(), QStandardPaths::standardLocations(QStandardPaths::ConfigLocation)[0] + "/" + qAppName());
        QCOMPARE(AppPaths::statsDir(), QDir::home().absolutePath() + "/androidprocmon/stats/");
#else
        QSKIP("Unix paths");
#endif
    }

    void migrateCopiesMissingOnly()
    {
        QTemporaryDir oldDir, newDir;
        writeFile(oldDir.path() + "/filters_list", "old filters");
        writeFile(oldDir.path() + "/exec_history", "old history");
        writeFile(oldDir.path() + "/ini/androidprocmon.ini", "[General]\nadbPath=C:/adb.exe\n");
        writeFile(oldDir.path() + "/unrelated.txt", "stays");
        writeFile(newDir.path() + "/exec_history", "new history");   // already there: kept

        const QStringList copied = AppPaths::migrateConfig(oldDir.path(), newDir.path());
        QCOMPARE(copied, QStringList({"filters_list", "ini/androidprocmon.ini"}));
        QCOMPARE(readFile(newDir.path() + "/filters_list"), QByteArray("old filters"));
        QCOMPARE(readFile(newDir.path() + "/exec_history"), QByteArray("new history"));
        QCOMPARE(readFile(newDir.path() + "/ini/androidprocmon.ini"), QByteArray("[General]\nadbPath=C:/adb.exe\n"));
        QVERIFY(!QFile::exists(newDir.path() + "/unrelated.txt"));
        QVERIFY(!QFile::exists(newDir.path() + "/chart_rules.json"));
        // copies, the old files stay (the program folder may be read-only anyway)
        QVERIFY(QFile::exists(oldDir.path() + "/filters_list"));
        // a second start copies nothing
        QVERIFY(AppPaths::migrateConfig(oldDir.path(), newDir.path()).isEmpty());
    }

    void migrateCopyIsWritable()
    {
        QTemporaryDir oldDir, newDir;
        writeFile(oldDir.path() + "/filters_list", "x");
        QFile(oldDir.path() + "/filters_list").setPermissions(QFile::ReadOwner | QFile::ReadUser);
        AppPaths::migrateConfig(oldDir.path(), newDir.path());
        QVERIFY(QFileInfo(newDir.path() + "/filters_list").isWritable());
    }

    void migrateSameFolderDoesNothing()
    {
        QTemporaryDir dir;
        writeFile(dir.path() + "/filters_list", "x");
        QVERIFY(AppPaths::migrateConfig(dir.path(), dir.path() + "/.").isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestAppPaths)
#include "tst_apppaths.moc"
