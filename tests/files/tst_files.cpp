/* File system: partitions, disk I/O, app storage, the folder watch and a process's open files
 * (recorded on the SM-G930F), the monitors' tables and csv
 */
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMap>
#include <QProcess>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include "appactions.h"
#include "diskiomonitor.h"
#include "fileactivitymonitor.h"
#include "filesystem.h"
#include "filetransfer.h"
#include "remotefiles.h"
#include "screencapture.h"
#include "processactions.h"
#include "parsers.h"
#include "testutil.h"

namespace {
QString runSh(const QString &command)
{
    QProcess sh;
    sh.start("/bin/sh", {"-c", command});
    sh.waitForFinished(5000);
    return QString::fromUtf8(sh.readAllStandardOutput());
}

QString dumpListing(const RemoteFiles::Listing &listing)
{
    QString out = "path=" + listing.path + " error=[" + listing.error + "] unreadable=" + QString::number(listing.unreadable)
                  + " asApp=" + QString::number(listing.asApp) + "\n";
    for (const RemoteFiles::Entry &e : listing.entries)
        {
            out += QString("%1|%2|dir=%3|link=%4|%5|%6|%7|%8|%9\n")
                       .arg(e.name, e.type).arg(e.dir).arg(e.link).arg(e.target).arg(e.size).arg(e.modified).arg(e.mode, e.owner + ":" + e.group);
        }
    return out;
}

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
        // was a known bug: the count went into a "%1" of the folder name and "head -n %2" stayed
        QVERIFY(FileSystem::watchCommand("/sdcard/50%1off", true, 300).contains("d=$(find \"/sdcard/50%1off\" -type d 2>/dev/null | head -n 300);"));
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
        // was a known bug: an app's process named "%1" got the seconds, the loop ran "sleep %3"
        const QString odd = FileSystem::processFilesCommand("x%1y", 2);
        QVERIFY(odd.startsWith("while true; do for p in $(pidof \"x%1y\"); do"));
        QVERIFY(odd.endsWith("echo __APM_FILES__; sleep 2; done"));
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
        QCOMPARE(uninstallSystemCommand("com.example.bloat"), QString("pm uninstall --user 0 'com.example.bloat'"));
        QCOMPARE(restoreCommand("com.example.bloat"), QString("cmd package install-existing 'com.example.bloat'"));
        QCOMPARE(removedSystemPackagesCommand(), QString("pm list packages -s -u; echo __APM_INSTALLED__; pm list packages -s"));
        // removed for the user: listed with -u, not without
        QCOMPARE(parseRemovedSystemPackages("package:com.example.z\npackage:android\npackage:com.example.bloat\r\n"
                                            "__APM_INSTALLED__\npackage:android\n"),
                 QStringList({"com.example.bloat", "com.example.z"}));
        QVERIFY(parseRemovedSystemPackages("package:android\n__APM_INSTALLED__\npackage:android\n").isEmpty());
        // no marker (adb failed): nothing, not all of them
        QVERIFY(parseRemovedSystemPackages("package:com.example.bloat\n").isEmpty());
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

    // the browser's paths: typed ones made absolute and plain
    void remotePaths()
    {
        QCOMPARE(RemoteFiles::normalize(""), QString("/"));
        QCOMPARE(RemoteFiles::normalize("sdcard//Download/./x/../"), QString("/sdcard/Download"));
        QCOMPARE(RemoteFiles::normalize("/../.."), QString("/"));
        QCOMPARE(RemoteFiles::parent("/sdcard/Download"), QString("/sdcard"));
        QCOMPARE(RemoteFiles::parent("/sdcard"), QString("/"));
        QCOMPARE(RemoteFiles::parent("/"), QString("/"));
        QCOMPARE(RemoteFiles::join("/", "sdcard"), QString("/sdcard"));
        QCOMPARE(RemoteFiles::join("/sdcard/", "a b"), QString("/sdcard/a b"));
        QVERIFY(RemoteFiles::isValidName("it's a|b"));
        QVERIFY(!RemoteFiles::isValidName(""));
        QVERIFY(!RemoteFiles::isValidName(".."));
        QVERIFY(!RemoteFiles::isValidName("a/b"));
        QVERIFY(!RemoteFiles::isValidName("a\nb"));
    }

    // the SM-G930F's /: links to folders and files, /data/data that the shell enters but can't read, a missing folder
    void remoteListing()
    {
        const RemoteFiles::Listing root = RemoteFiles::parseListing("/", testutil::fixture("android8_toybox073/ls_root.txt"));
        QVERIFY(root.error.isEmpty());
        QVERIFY(root.entries.size() > 40);
        APM_COMPARE_GOLDEN("files_ls_root", dumpListing(root));
        const RemoteFiles::Listing data = RemoteFiles::parseListing("/data/data", testutil::fixture("android8_toybox073/ls_data_data.txt"));
        QVERIFY(data.unreadable);
        QVERIFY(data.entries.isEmpty());
        QVERIFY(data.error.isEmpty());
        const RemoteFiles::Listing missing = RemoteFiles::parseListing("/nope", testutil::fixture("android8_toybox073/ls_missing.txt"));
        QCOMPARE(missing.error, QString("No such file or directory"));
        // read as the app: the run-as line first, the lines with \r of an old adb
        const RemoteFiles::Listing app = RemoteFiles::parseListing("/data/data/com.example.app",
            "__APM_RUNAS__\r\n__APM_LS__\r\ndirectory|4096|1|drwxrwx--x|u0_a99|u0_a99|files\r\n__APM_END__\r\n");
        QVERIFY(app.asApp);
        QCOMPARE(app.entries.size(), 1);
        QCOMPARE(app.entries.at(0).name, QString("files"));
        QVERIFY(app.entries.at(0).dir);
        QCOMPARE(RemoteFiles::parseListing("/x", "").error, QString("No answer from the device"));
        // adb's own trouble is told whole, not as if the folder were missing
        QCOMPARE(RemoteFiles::parseListing("/x", "adb: Cannot mkdir '/home/me/.android': No such file or directory\n").error,
                 QString("adb: Cannot mkdir '/home/me/.android': No such file or directory"));
    }

    // the listing command in a real sh, on names that try to break it: quotes, '|', spaces, a leading dash,
    // a command substitution, hidden files, links to a folder, a file and nowhere
    void remoteListingInSh()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir dir(tmp.path());
        const auto write = [&dir](const QString &name, const QByteArray &bytes)
        {
            QFile file(dir.filePath(name));
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write(bytes);
        };
        write("plain.txt", "12345");
        write("it's a|b c", "x");
        write("-dash", "");
        write(".hidden", "hh");
        write("$(touch pwned)", "1");
        QVERIFY(dir.mkdir("folder"));
        QVERIFY(QFile::link("folder", dir.filePath("tofolder")));
        QVERIFY(QFile::link("plain.txt", dir.filePath("tofile")));
        QVERIFY(QFile::link("nowhere", dir.filePath("broken")));
        const RemoteFiles::Listing listing = RemoteFiles::parseListing(tmp.path(), runSh(RemoteFiles::listCommand(tmp.path())));
        QVERIFY2(listing.error.isEmpty(), qPrintable(listing.error));
        QMap<QString, RemoteFiles::Entry> byName;
        for (const RemoteFiles::Entry &e : listing.entries)
            byName.insert(e.name, e);
        QCOMPARE(QStringList(byName.keys()), QStringList({"$(touch pwned)", "-dash", ".hidden", "broken", "folder", "it's a|b c", "plain.txt", "tofile", "tofolder"}));
        QCOMPARE(byName["plain.txt"].size, 5);
        QCOMPARE(byName["it's a|b c"].size, 1);
        QVERIFY(byName["folder"].dir && !byName["folder"].link);
        QVERIFY(byName["tofolder"].dir && byName["tofolder"].link);
        QCOMPARE(byName["tofolder"].target, QString("folder"));
        QVERIFY(!byName["tofile"].dir && byName["tofile"].link);
        QVERIFY(byName["broken"].link && !byName["broken"].dir);
        QVERIFY(!QFile::exists(dir.filePath("pwned")));
        QVERIFY(!QFile::exists("pwned"));
        // a folder that is not there, and an empty one
        QVERIFY(!RemoteFiles::parseListing("/x", runSh(RemoteFiles::listCommand(tmp.path() + "/none"))).error.isEmpty());
        const RemoteFiles::Listing empty = RemoteFiles::parseListing("/x", runSh(RemoteFiles::listCommand(tmp.path() + "/folder")));
        QVERIFY(empty.error.isEmpty());
        QVERIFY(empty.entries.isEmpty());
    }

    // delete, rename, new folder in a real sh; "/" is never deleted
    void remoteCommandsInSh()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString odd = tmp.path() + "/it's a $(x)";
        QCOMPARE(RemoteFiles::commandError(runSh(RemoteFiles::makeFolderCommand(odd))), QString());
        QVERIFY(QFileInfo(odd).isDir());
        QVERIFY(!RemoteFiles::commandError(runSh(RemoteFiles::makeFolderCommand(odd))).isEmpty());
        const QString renamed = tmp.path() + "/-renamed";
        QCOMPARE(RemoteFiles::commandError(runSh(RemoteFiles::renameCommand(odd, renamed))), QString());
        QVERIFY(QFileInfo(renamed).isDir());
        QVERIFY(QDir().mkpath(renamed + "/inside/deeper"));
        QCOMPARE(RemoteFiles::commandError(runSh(RemoteFiles::removeCommand({renamed}))), QString());
        QVERIFY(!QFileInfo::exists(renamed));
        QCOMPARE(RemoteFiles::removeCommand({"/sdcard/x", "/sdcard/.."}), QString());
        QCOMPARE(RemoteFiles::removeCommand({}), QString());
        QCOMPARE(RemoteFiles::commandError("rm: /system/x: Read-only file system\n__APM_RC__ 1\n"), QString("Read-only file system"));
        QCOMPARE(RemoteFiles::commandError("__APM_RUNAS__\n__APM_RC__ 0\n"), QString());
        QCOMPARE(RemoteFiles::commandError("__APM_RC__ 2\n"), QString("It ended with code 2"));
        QCOMPARE(RemoteFiles::commandError("error: device offline"), QString("error: device offline"));
    }

    // adb's arguments for copies: paths stay one argument each; through run-as or su the bytes only
    void transferArguments()
    {
        QCOMPARE(FileTransfer::pullArguments("SER", "/sdcard/a b.txt", "/home/me/a b.txt"),
                 QStringList({"-s", "SER", "pull", "/sdcard/a b.txt", "/home/me/a b.txt"}));
        QCOMPARE(FileTransfer::pushArguments("SER", "/home/me/x y", "/sdcard/Download"),
                 QStringList({"-s", "SER", "push", "/home/me/x y", "/sdcard/Download/"}));
        QCOMPARE(FileTransfer::catArguments("SER", "/data/data/com.example.app/it's", FileTransfer::Access::App, "com.example.app"),
                 QStringList({"-s", "SER", "exec-out", "run-as 'com.example.app' cat '/data/data/com.example.app/it'\\''s' 2>/dev/null"}));
        QCOMPARE(FileTransfer::catArguments("SER", "/data/x", FileTransfer::Access::Root, QString()).last(),
                 ProcessActions::asRoot("cat '/data/x'") + " 2>/dev/null");
        QCOMPARE(FileTransfer::adbError("adb: error: failed to stat remote object '/x': No such file or directory\n", 1),
                 QString("failed to stat remote object '/x': No such file or directory"));
        QCOMPARE(FileTransfer::adbError("", 1), QString("adb ended with code 1"));
    }

    // was a known bug: a device's file named "..\..\x.bat" or "C:\x" was pulled to that path on Windows
    void localNames_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<QString>("windows");
        QTest::newRow("plain") << "photo 1.jpg" << "photo 1.jpg";
        QTest::newRow("unicode") << "фото.jpg" << "фото.jpg";
        QTest::newRow("up and out") << "..\\..\\Startup\\x.bat" << ".._.._Startup_x.bat";
        QTest::newRow("absolute") << "C:\\Windows\\x.dll" << "C__Windows_x.dll";
        QTest::newRow("forbidden") << "a*b?c\"d<e>f|g" << "a_b_c_d_e_f_g";
        QTest::newRow("control") << QString("a\tb\nc") << "a_b_c";
        QTest::newRow("trailing") << "notes. " << "notes__";
        QTest::newRow("reserved") << "CON" << "_CON";
        QTest::newRow("reserved, ext") << "nul.txt" << "_nul.txt";
        QTest::newRow("reserved, digit") << "com1" << "_com1";
        QTest::newRow("not reserved") << "console.log" << "console.log";
        QTest::newRow("dots") << ".." << "__";
    }
    void localNames()
    {
        QFETCH(QString, name);
        QFETCH(QString, windows);
        QCOMPARE(FileTransfer::windowsName(name), windows);
#ifdef Q_OS_WIN
        QCOMPARE(FileTransfer::localName(name), windows);
#else
        // elsewhere the name is a file name as it is
        QCOMPARE(FileTransfer::localName(name), name);
#endif
        QVERIFY(!QDir::isAbsolutePath(FileTransfer::windowsName(name)));
    }

    // a copy through run-as or su: exec-out tells no exit code, the listed size tells whether all came;
    // what came short is not left behind
    void transferThroughCat()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        // a stand-in adb: exec-out sends "12345" whatever is asked
        const QString adb = tmp.path() + "/adb";
        QFile script(adb);
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.write("#!/bin/sh\n[ \"$3\" = exec-out ] && printf 12345\n");
        script.close();
        script.setPermissions(script.permissions() | QFileDevice::ExeOwner);
        FileTransfer transfer;
        QSignalSpy done(&transfer, &FileTransfer::finished);
        FileTransfer::Item whole{"/data/data/com.example.app/files/a.txt", tmp.path() + "/a.txt", 5};
        FileTransfer::Item cut{"/data/data/com.example.app/files/big.bin", tmp.path() + "/big.bin", 9};
        transfer.pull(adb, "SER", {whole, cut}, FileTransfer::Access::App, "com.example.app");
        QVERIFY(transfer.isRunning());
        QVERIFY(done.wait(5000));
        QCOMPARE(done.first().at(0).toInt(), 1);
        QCOMPARE(done.first().at(1).toStringList(), QStringList({"big.bin: 5 of 9 bytes came"}));
        QFile a(tmp.path() + "/a.txt");
        QVERIFY(a.open(QIODevice::ReadOnly));
        QCOMPARE(a.readAll(), QByteArray("12345"));
        QVERIFY(!QFileInfo::exists(tmp.path() + "/big.bin"));
        QVERIFY(!transfer.isRunning());
    }

    // adb pull stopped half way (cancel, or the program closed): its file is not left as if whole
    void transferCutShort()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        // a stand-in adb: pull writes a part of the file, then waits as for a slow device
        const QString adb = tmp.path() + "/adb";
        QFile script(adb);
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.write("#!/bin/sh\n[ \"$3\" = pull ] && printf part > \"$5\"\nexec sleep 30\n");
        script.close();
        script.setPermissions(script.permissions() | QFileDevice::ExeOwner);
        const QString local = tmp.path() + "/video.mp4";

        FileTransfer transfer;
        QSignalSpy done(&transfer, &FileTransfer::finished);
        transfer.pull(adb, "SER", {FileTransfer::Item{"/sdcard/video.mp4", local, 100}}, FileTransfer::Access::Shell);
        QTRY_VERIFY(QFileInfo(local).size() > 0);
        transfer.cancel();
        QVERIFY(done.wait(5000));
        QCOMPARE(done.first().at(0).toInt(), 0);
        QVERIFY(!QFileInfo::exists(local));

        auto *closing = new FileTransfer;
        closing->pull(adb, "SER", {FileTransfer::Item{"/sdcard/video.mp4", local, 100}}, FileTransfer::Access::Shell);
        QTRY_VERIFY(QFileInfo(local).size() > 0);
        delete closing;
        QVERIFY(!QFileInfo::exists(local));
    }

    // gone while an install runs (the program closed): adb is stopped, not left to Qt's warning
    void installerClosed()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString adb = tmp.path() + "/adb";
        QFile script(adb);
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.write("#!/bin/sh\nexec sleep 30\n");
        script.close();
        script.setPermissions(script.permissions() | QFileDevice::ExeOwner);
        testutil::ProcessLeftRunning left;
        auto *installer = new AppInstaller;
        installer->install(adb, "SER", tmp.path() + "/app.apk", false);
        QTRY_VERIFY(installer->isRunning());
        delete installer;
        QCOMPARE(left.warnings(), 0);
    }

    // the device's screen: screencap's PNG, screenrecord into /data/local/tmp, stopped with Ctrl+C
    void screenCommands()
    {
        QCOMPARE(ScreenCapture::screenshotArguments("SER"), QStringList({"-s", "SER", "exec-out", "screencap -p"}));
        const QString remote = ScreenCapture::remotePath(1764670000123);
        QCOMPARE(remote, QString("/data/local/tmp/apm_screen_1764670000123.mp4"));
        QCOMPARE(ScreenCapture::recordCommand(remote, 30), "screenrecord --time-limit 30 '" + remote + "'");
        // screenrecord's own limit
        QVERIFY(ScreenCapture::recordCommand(remote, 500).contains("--time-limit 180 "));
        QVERIFY(ScreenCapture::recordCommand(remote, 0).contains("--time-limit 1 "));
        QCOMPARE(ScreenCapture::removeCommand(remote), "rm -f '" + remote + "'");
        // the pattern pkill gets, as the device's sh hands it over
        QProcess sh;
        sh.start("/bin/sh", {"-c", "pkill() { printf '%s' \"$3\"; }; " + ScreenCapture::stopCommand(remote)});
        QVERIFY(sh.waitForFinished(5000));
        const QRegularExpression pattern(QString::fromUtf8(sh.readAllStandardOutput()));
        QVERIFY(pattern.isValid());
        // this recording, not another one, not the shell that runs pkill (its command line has the pattern)
        QVERIFY(pattern.match("screenrecord --time-limit 180 " + remote).hasMatch());
        QVERIFY(!pattern.match("screenrecord --time-limit 180 /data/local/tmp/apm_screen_17646700001234.mp4").hasMatch());
        QVERIFY(!pattern.match("screenrecord /sdcard/mine.mp4").hasMatch());
        QVERIFY(!pattern.match("sh -c " + ScreenCapture::stopCommand(remote)).hasMatch());
        QVERIFY(ScreenCapture::isPng(QByteArray("\x89PNG\r\n\x1a\n\0\0", 10)));
        QVERIFY(!ScreenCapture::isPng("Error: Unable to get the display\n"));
    }

    // a picture is kept, a complaint is said and leaves no file
    void screenshotThroughAdb()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString adb = tmp.path() + "/adb";
        QFile script(adb);
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.write("#!/bin/sh\n[ \"$2\" = SER ] && printf '\\211PNG\\r\\n\\032\\npicture' && exit 0\n"
                     "echo 'Error: Unable to get the display'\n");
        script.close();
        script.setPermissions(script.permissions() | QFileDevice::ExeOwner);
        ScreenCapture capture;
        QSignalSpy saved(&capture, &ScreenCapture::screenshotSaved);
        QSignalSpy failed(&capture, &ScreenCapture::failed);
        capture.screenshot(adb, "SER", tmp.path() + "/shot.png");
        QVERIFY(capture.isTakingScreenshot());
        QVERIFY(saved.wait(5000));
        QCOMPARE(saved.first().at(0).toString(), tmp.path() + "/shot.png");
        QFile shot(tmp.path() + "/shot.png");
        QVERIFY(shot.open(QIODevice::ReadOnly));
        QCOMPARE(shot.readAll(), QByteArray("\x89PNG\r\n\x1a\npicture"));
        capture.screenshot(adb, "OTHER", tmp.path() + "/no.png");
        QVERIFY(failed.wait(5000));
        QCOMPARE(failed.first().at(0).toString(), QString("Error: Unable to get the display"));
        QVERIFY(!QFileInfo::exists(tmp.path() + "/no.png"));
        QCOMPARE(saved.size(), 1);
    }

    // closed while the video is copied, or right after: neither its part here nor the device's file is left behind;
    // a screenshot taken during a recording keeps its own file
    void screenCaptureClosed()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        // a stand-in adb: the recording ends at once, its copy writes a part and waits (a quick one is whole),
        // rm takes a moment; the device's commands are logged
        const QString adb = tmp.path() + "/adb";
        const QString log = tmp.path() + "/calls.log";
        QFile script(adb);
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.write(("#!/bin/sh\n"
                      "case \"$3 $4\" in\n"
                      "'exec-out screencap -p') printf '\\211PNG\\r\\n\\032\\npicture' ;;\n"
                      "'shell screenrecord'*) exit 0 ;;\n"
                      "'shell rm'*) sleep 1; echo \"$4\" >> '" + log + "' ;;\n"
                      "pull*) printf part > \"$5\"; case \"$5\" in *quick.mp4) exit 0 ;; esac; exec sleep 30 ;;\n"
                      "esac\n").toUtf8());
        script.close();
        script.setPermissions(script.permissions() | QFileDevice::ExeOwner);
        const auto removals = [&log]()
        {
            QFile file(log);
            return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()).count("rm -f '/data/local/tmp/apm_screen_") : 0;
        };
        const QString video = tmp.path() + "/video.mp4";
        const QString picture = tmp.path() + "/shot.png";

        auto *capture = new ScreenCapture;
        QSignalSpy saved(capture, &ScreenCapture::screenshotSaved);
        capture->startRecording(adb, "SER", video, 1);
        capture->screenshot(adb, "SER", picture);
        QVERIFY(saved.wait(5000));
        QTRY_VERIFY(QFileInfo(video).size() > 0);
        QVERIFY(capture->isRecording() == false);
        delete capture;
        QVERIFY(!QFileInfo::exists(video));
        QFile shot(picture);
        QVERIFY(shot.open(QIODevice::ReadOnly));
        QVERIFY(ScreenCapture::isPng(shot.readAll()));
        QTRY_COMPARE(removals(), 1);

        // copied, the device's file being removed when it is closed
        const QString quick = tmp.path() + "/quick.mp4";
        capture = new ScreenCapture;
        QSignalSpy recorded(capture, &ScreenCapture::recordingSaved);
        capture->startRecording(adb, "SER", quick, 1);
        QVERIFY(recorded.wait(5000));
        delete capture;
        QVERIFY(QFileInfo(quick).size() > 0);
        QTRY_COMPARE(removals(), 2);
    }
};

QTEST_GUILESS_MAIN(TestFiles)
#include "tst_files.moc"
