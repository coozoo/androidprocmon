/* File system: partitions, disk I/O, app storage, the folder watch and a process's open files
 * (recorded on the SM-G930F), the monitors' tables and csv
 */
#include <QSignalSpy>
#include <QTest>
#include "appactions.h"
#include "diskiomonitor.h"
#include "fileactivitymonitor.h"
#include "filesystem.h"
#include "processactions.h"
#include "parsers.h"
#include "testutil.h"

namespace {
QStringList rounds(const QString &text, const QString &marker)
{
    QString buffer = text;
    return parsers::takeFrames(buffer, marker);
}
}

class TestFiles : public QObject
{
    Q_OBJECT
private slots:
    void partitions()
    {
        QStringList out;
        for (const FileSystem::Partition &p : FileSystem::parsePartitions(testutil::fixture("android8_toybox073/partitions.txt")))
            out << QString("%1 on %2 type=%3 %4 size=%5 used=%6 free=%7").arg(p.device, p.mount, p.type, p.readOnly ? "ro" : "rw")
                       .arg(p.sizeKb, 0, 'f', 0).arg(p.usedKb, 0, 'f', 0).arg(p.freeKb, 0, 'f', 0);
        APM_COMPARE_GOLDEN("files_partitions_android8", out.join('\n') + '\n');
        QVERIFY(FileSystem::partitionsCommand().contains("df -k") && FileSystem::partitionsCommand().contains("/proc/mounts"));
    }

    void wholeDisks()
    {
        for (const QString &name : {"sda", "sdd", "mmcblk0", "nvme0n1", "dm-1", "zram0", "vnswap0", "vda"})
            QVERIFY2(FileSystem::isWholeDisk(name), qPrintable(name));
        for (const QString &name : {"sda1", "sda18", "mmcblk0p3", "nvme0n1p2", "loop0", "ram3"})
            QVERIFY2(!FileSystem::isWholeDisk(name), qPrintable(name));
    }

    void diskRates()
    {
        const QStringList two = rounds(testutil::fixture("android8_toybox073/diskstats_rounds.txt"), FileSystem::diskMarker());
        QCOMPARE(two.size(), 2);
        const QList<FileSystem::DiskCounters> a = FileSystem::parseDiskstats(two[0]);
        const QList<FileSystem::DiskCounters> b = FileSystem::parseDiskstats(two[1]);
        QStringList out{"disks: " + [&a] { QStringList n; for (const auto &d : a) n << d.name; return n.join(' '); }(),
                        "active: " + FileSystem::activeDisks(b).join(' ')};
        for (const FileSystem::DiskRate &r : FileSystem::diskRates(a, b, 2.0))
            out << QString("%1 read=%2 kB/s write=%3 kB/s reads=%4/s writes=%5/s busy=%6%").arg(r.name).arg(r.readKBs).arg(r.writeKBs)
                       .arg(r.readsPerS).arg(r.writesPerS).arg(r.busyPercent);
        // no time between the readings, counters going back: unknown
        QCOMPARE(FileSystem::diskRates(a, b, 0)[0].readKBs, -1.0);
        QCOMPARE(FileSystem::diskRates(b, a, 2)[1].writeKBs, -1.0);
        APM_COMPARE_GOLDEN("files_diskio_android8", out.join('\n') + '\n');
    }

    void diskMonitor()
    {
        AdbClient adb;
        DeviceSession session;
        DiskIoMonitor monitor(&adb, &session);
        monitor.setLogEnabled(false);
        QSignalSpy data(&monitor, &DiskIoMonitor::newData);
        QSignalSpy layout(&monitor, &DiskIoMonitor::layoutChanged);
        const QStringList two = rounds(testutil::fixture("android8_toybox073/diskstats_rounds.txt"), FileSystem::diskMarker());
        monitor.applyRound(two[0], "2026-11-29 10:00:00.000", 0);
        QCOMPARE(data.count(), 0);
        monitor.applyRound(two[1], "2026-11-29 10:00:02.000", 2.0);
        QCOMPARE(data.count(), 1);
        QCOMPARE(layout.count(), 1);
        APM_COMPARE_GOLDEN("files_diskio_monitor", testutil::dumpModel(monitor.model()) + "headers: " + data[0][0].toString() + "\nline: "
                                                       + data[0][1].toString() + "\nrules: " + layout[0][0].toString() + "\n");
        QVERIFY(FileSystem::diskCommand(3) == "while true; do cat /proc/diskstats; echo __APM_DISK__; sleep 3; done");
    }

    void appStorage()
    {
        const FileSystem::AppStorage storage = FileSystem::parseAppStorage(testutil::fixture("android8_toybox073/dumpsys_diskstats.txt"));
        QStringList out;
        for (const auto &item : storage.summary)
            out << item.first + ": " + item.second;
        out << QString("apps: %1").arg(storage.apps.size());
        QList<FileSystem::AppSize> apps = storage.apps;
        std::sort(apps.begin(), apps.end(), [](const auto &x, const auto &y) { return x.total() > y.total(); });
        for (int i = 0; i < 5; ++i)
            out << QString("%1 app=%2 data=%3 cache=%4 total=%5").arg(apps[i].package).arg(apps[i].app).arg(apps[i].data).arg(apps[i].cache).arg(apps[i].total());
        APM_COMPARE_GOLDEN("files_appstorage_android8", out.join('\n') + '\n');
        // Android 9+: data sizes too
        const FileSystem::AppStorage newer = FileSystem::parseAppStorage(
            "Package Names: [\"a.b\",\"c.d\"]\nApp Sizes: [10,20]\nApp Data Sizes: [100,200]\nCache Sizes: [1,2]\n");
        QCOMPARE(newer.apps.size(), 2);
        QCOMPARE(newer.apps[1].data, qint64(200));
        QCOMPARE(newer.apps[1].total(), qint64(222));
        QCOMPARE(FileSystem::formatBytes(8578027520.0), QString("8.0 GiB"));
    }

    void inotify()
    {
        const FileSystem::FileEvent inFolder = FileSystem::parseInotify("n\t/sdcard/Download/apm dir\tf 1.txt\r");
        QCOMPARE(inFolder.codes, QString("n"));
        QCOMPARE(inFolder.path, QString("/sdcard/Download/apm dir/f 1.txt"));
        const FileSystem::FileEvent itself = FileSystem::parseInotify("0\t/sdcard/Download/apm dir");
        QCOMPARE(itself.path, QString("/sdcard/Download/apm dir"));
        QVERIFY(FileSystem::parseInotify("__APM_WATCH__").codes.isEmpty());
        QCOMPARE(FileSystem::eventNames("cw"), QString("modified, closed after writing"));
        QCOMPARE(FileSystem::eventNames("+"), QString("opened"));
    }

    void watchCommand()
    {
        QCOMPARE(FileSystem::shellQuoted("/sdcard/a \"b\" $c `d` \\e"), QString("\"/sdcard/a \\\"b\\\" \\$c \\`d\\` \\\\e\""));
        const QString recursive = FileSystem::watchCommand("/sdcard/Download", true, 300);
        QVERIFY(recursive.contains("d=$(find \"/sdcard/Download\" -type d 2>/dev/null | head -n 300);"));
        QVERIFY(recursive.contains("inotifyd - \"$@\" & w=$!; while sleep 2; do echo __APM_WATCH__ || break; done; kill $w"));
        // it may go into su -c '...'
        QVERIFY(!recursive.contains('\''));
        QVERIFY(FileSystem::watchCommand("/data/data/x", false).contains("d=\"/data/data/x\";"));
    }

    // the recorded watch: a file written and deleted in a subfolder with spaces
    void folderMonitor()
    {
        AdbClient adb;
        FileActivityMonitor monitor(&adb);
        QSignalSpy status(&monitor, &FileActivityMonitor::status);
        for (const QString &line : testutil::fixture("android8_toybox073/folder_watch.txt").split('\n', Qt::SkipEmptyParts))
            monitor.applyWatchLine(line, "2026-11-29 10:00:00.000");
        QCOMPARE(status.count(), 1);
        QCOMPARE(status[0][0].toString(), QString("Watching 2 folder(s)"));
        APM_COMPARE_GOLDEN("files_folder_watch", testutil::dumpModel(monitor.events()));
    }

    // a burst over the cap: the newest kept, every event counted (the view follows them)
    void eventsCapped()
    {
        AdbClient adb;
        FileActivityMonitor monitor(&adb);
        QSignalSpy added(&monitor, &FileActivityMonitor::eventsAdded);
        QString round = "__APM_PROC__ 1\n";
        for (int fd = 0; fd < FileActivityMonitor::maxEvents + 500; ++fd)
            round += QString("l-wx------ 1 shell shell 64 2026-11-29 14:40 %1 -> /data/local/tmp/f%1\n").arg(fd);
        monitor.applyFilesRound("__APM_PROC__ 1\n", "t0", 0);
        monitor.applyFilesRound(round, "t1", 1);
        QCOMPARE(monitor.events()->rowCount(), FileActivityMonitor::maxEvents);
        QCOMPARE(added.last()[0].toInt(), FileActivityMonitor::maxEvents + 500);
        QCOMPARE(monitor.events()->index(monitor.events()->rowCount() - 1, 2).data().toString(),
                 QString("/data/local/tmp/f%1").arg(FileActivityMonitor::maxEvents + 499));
    }

    void processFiles()
    {
        const QStringList rs = rounds(testutil::fixture("android8_toybox073/process_files.txt"), FileSystem::filesMarker());
        QCOMPARE(rs.size(), 3);
        const QList<FileSystem::ProcessFiles> first = FileSystem::parseProcessFiles(rs[0]);
        QCOMPARE(first.size(), 1);
        QCOMPARE(first[0].fds.value(3), QString("/system/etc/hosts"));
        QCOMPARE(first[0].io.value("rchar"), qint64(24910));
        QCOMPARE(FileSystem::parseProcessFiles(rs[2])[0].error, QString("Permission denied"));
        QVERIFY(FileSystem::isFile("/data/local/tmp/apm_w.log"));
        QVERIFY(!FileSystem::isFile("/dev/null"));
        QVERIFY(!FileSystem::isFile("socket:[4228758]"));
        QVERIFY(!FileSystem::isFile("pipe:[123]"));
        // a file open twice, then once: one closed; a process gone: all its files closed
        FileSystem::ProcessFiles a{1, {}, {{3, "/x"}, {4, "/x"}, {5, "/y"}}, {}};
        FileSystem::ProcessFiles b{1, {}, {{3, "/x"}}, {}};
        const QList<FileSystem::FileEvent> closed = FileSystem::diffProcessFiles({a}, {b});
        QCOMPARE(closed.size(), 2);
        QCOMPARE(FileSystem::diffProcessFiles({a}, {}).size(), 3);
        QVERIFY(FileSystem::processFilesCommand("com.example.app", 2).startsWith("while true; do for p in $(pidof \"com.example.app\"); do"));
    }

    void processMonitor()
    {
        AdbClient adb;
        FileActivityMonitor monitor(&adb);
        QSignalSpy status(&monitor, &FileActivityMonitor::status);
        const QStringList rs = rounds(testutil::fixture("android8_toybox073/process_files.txt"), FileSystem::filesMarker());
        monitor.applyFilesRound(rs[0], "2026-11-29 10:00:00.000", 0);
        // the files open at the start are not events
        QCOMPARE(monitor.events()->rowCount(), 0);
        QString out = "first round:\n" + testutil::dumpModel(monitor.openFiles()) + "status: " + status.last()[0].toString() + "\n";
        monitor.applyFilesRound(rs[1], "2026-11-29 10:00:03.000", 3.0);
        out += "second round:\n" + testutil::dumpModel(monitor.openFiles()) + testutil::dumpModel(monitor.events()) + "status: " + status.last()[0].toString() + "\n";
        monitor.applyFilesRound(rs[2], "2026-11-29 10:00:06.000", 3.0);
        out += "another user's process:\nstatus: " + status.last()[0].toString() + "\n";
        monitor.applyFilesRound("", "2026-11-29 10:00:09.000", 3.0);
        out += "none running:\nstatus: " + status.last()[0].toString() + "\n";
        APM_COMPARE_GOLDEN("files_process_monitor", out);
    }

    // an app's process without root: run-as where the app is debuggable, the reason where it isn't
    void processMonitorAsApp()
    {
        AdbClient adb;
        adb.setBinary("/nonexistent/adb");
        FileActivityMonitor monitor(&adb);
        QSignalSpy status(&monitor, &FileActivityMonitor::status);
        const QStringList rs = rounds(testutil::fixture("android8_toybox073/process_files.txt"), FileSystem::filesMarker());
        monitor.watchProcess("serial", "com.example.app:remote", 2, false);
        monitor.applyFilesRound(ProcessActions::runAsMarker() + "\n" + rs[0], "2026-11-29 10:00:00.000", 0);
        QVERIFY(status.last()[0].toString().startsWith("as com.example.app (run-as); "));
        QVERIFY(monitor.openFiles()->rowCount() > 0);
        monitor.watchProcess("serial", "com.example.app", 2, false);
        monitor.applyFilesRound(rs[2], "2026-11-29 10:00:03.000", 0);
        QVERIFY2(status.last()[0].toString().endsWith("Permission denied (the app is not debuggable: root is needed)"), qPrintable(status.last()[0].toString()));
        // as root: no run-as
        monitor.watchProcess("serial", "com.example.app", 2, true);
        monitor.applyFilesRound(rs[2], "2026-11-29 10:00:03.000", 0);
        QVERIFY(status.last()[0].toString().endsWith("(another user's process: root is needed)"));
    }

    // the open files change in place: a row still open stays the same row (the selection on it stays)
    void openFilesInPlace()
    {
        AdbClient adb;
        FileActivityMonitor monitor(&adb);
        monitor.applyFilesRound("__APM_PROC__ 7\nlrwx------ 1 u u 64 2026-11-29 10:00 3 -> /a\nlrwx------ 1 u u 64 2026-11-29 10:00 4 -> /b\n", "t0", 0);
        QCOMPARE(monitor.openFiles()->rowCount(), 2);
        const QPersistentModelIndex kept(monitor.openFiles()->index(1, 2));
        QCOMPARE(kept.data().toString(), QString("/b"));
        monitor.applyFilesRound("__APM_PROC__ 7\nlrwx------ 1 u u 64 2026-11-29 10:00 4 -> /b\nlrwx------ 1 u u 64 2026-11-29 10:00 5 -> /c\n", "t1", 1);
        QVERIFY(kept.isValid());
        QCOMPARE(kept.data().toString(), QString("/b"));
        QStringList files;
        for (int row = 0; row < monitor.openFiles()->rowCount(); ++row)
            files << monitor.openFiles()->index(row, 1).data().toString() + ":" + monitor.openFiles()->index(row, 2).data().toString();
        QCOMPARE(files, QStringList({"4:/b", "5:/c"}));
    }

    void appActions()
    {
        using namespace AppActions;
        QCOMPARE(installArguments("SER", "/home/me/My App.apk", false), QStringList({"-s", "SER", "install", "-r", "/home/me/My App.apk"}));
        QCOMPARE(installArguments("SER", "a.apk", true), QStringList({"-s", "SER", "install", "-r", "-d", "a.apk"}));
        QVERIFY(interpretInstall("Performing Streamed Install\nSuccess\n", 0).ok);
        // adb before 1.0.40 ends with 0 after a failure
        const InstallResult older = interpretInstall("Performing Streamed Install\nadb: failed to install a.apk: Failure [INSTALL_FAILED_VERSION_DOWNGRADE]\n", 0);
        QVERIFY(!older.ok);
        QVERIFY(older.downgrade());
        QCOMPARE(older.message, QString("A newer version of the app is installed."));
        const InstallResult signedOther = interpretInstall("Failure [INSTALL_FAILED_UPDATE_INCOMPATIBLE: Package com.example.app signatures do not match previously installed version; ignoring!]", 1);
        QCOMPARE(signedOther.code, QString("INSTALL_FAILED_UPDATE_INCOMPATIBLE"));
        QCOMPARE(signedOther.message, QString("The installed app is signed with another key: uninstall it first (its data goes with it). "
                                              "(Package com.example.app signatures do not match previously installed version; ignoring!)"));
        QCOMPARE(interpretInstall("Failure [INSTALL_FAILED_SOMETHING_NEW: what Android said]", 1).message, QString("what Android said"));
        QCOMPARE(interpretInstall("adb: failed to stat x.apk: No such file or directory\n", 1).message, QString("adb: failed to stat x.apk: No such file or directory"));
        QCOMPARE(interpretInstall("", 1).message, QString("adb ended with code 1"));
        QCOMPARE(parsePackages("package:com.example.a\r\npackage:com.example.b uid:10180\n\nWARNING: linker: x\n"), QSet<QString>({"com.example.a", "com.example.b"}));
        QCOMPARE(uninstallCommand("com.example.app"), QString("pm uninstall 'com.example.app'"));
        QCOMPARE(uninstallCommand("x'; reboot; '"), QString("pm uninstall 'x'\\''; reboot; '\\'''"));
    }

    void folderWatchAsApp()
    {
        AdbClient adb;
        adb.setBinary("/nonexistent/adb");
        FileActivityMonitor monitor(&adb);
        QSignalSpy status(&monitor, &FileActivityMonitor::status);
        monitor.watchFolder("serial", "/data/data/com.example.app", true, false);
        monitor.applyWatchLines({ProcessActions::runAsMarker(), FileSystem::watchMarker() + " 3"});
        QCOMPARE(status.last()[0].toString(), QString("Watching 3 folder(s) as com.example.app (run-as)"));
        QCOMPARE(monitor.events()->rowCount(), 0);
    }
};

QTEST_GUILESS_MAIN(TestFiles)
#include "tst_files.moc"
