/* Adb::parseDevices (adb devices -> the device list) and Adb::classify (what went wrong) */
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include "adberror.h"
#include "devicewatcher.h"
#include "testutil.h"

class TestAdbDevices : public QObject
{
    Q_OBJECT
private slots:
    void golden_data()
    {
        QTest::addColumn<QString>("fixture");
        QTest::addColumn<QString>("golden");
        QTest::newRow("android8 real") << "android8_toybox073/adb_devices.txt" << "adbdevices_android8";
        QTest::newRow("android8 real -l") << "android8_toybox073/adb_devices_l.txt" << "adbdevices_android8_l";
        QTest::newRow("all states") << "synthetic/adb_devices_states.txt" << "adbdevices_states";
        QTest::newRow("all states -l") << "synthetic/adb_devices_l_states.txt" << "adbdevices_l_states";
        QTest::newRow("daemon start") << "synthetic/adb_devices_daemon_start.txt" << "adbdevices_daemon_start";
        QTest::newRow("empty") << "synthetic/adb_devices_empty.txt" << "adbdevices_empty";
        QTest::newRow("version mismatch") << "synthetic/adb_devices_version_mismatch.txt" << "adbdevices_version_mismatch";
    }
    void golden()
    {
        QFETCH(QString, fixture);
        QFETCH(QString, golden);
        const QList<Adb::Device> devices = Adb::parseDevices(testutil::fixture(fixture));
        QStringList lines;
        lines << QString("count=%1").arg(devices.size());
        for (const Adb::Device &d : devices)
            lines << "[" + testutil::esc(d.serial) + "] state=[" + testutil::esc(d.state) + "] model=[" + d.model()
                         + "] usable=" + QString::number(d.isUsable()) + " network=" + QString::number(d.isNetwork());
        APM_COMPARE_GOLDEN(golden, lines.join('\n') + '\n');
    }

    // was a known bug: unauthorized/offline devices were dropped without a hint
    void unauthorizedDeviceIsListed()
    {
        const QList<Adb::Device> devices = Adb::parseDevices(testutil::fixture("synthetic/adb_devices_states.txt"));
        QStringList serials;
        for (const Adb::Device &d : devices)
            serials << d.serial;
        QVERIFY(serials.contains("R58M12ABCDE"));
        QCOMPARE(Adb::fromState(devices[serials.indexOf("R58M12ABCDE")].state).kind, Adb::ErrorKind::Unauthorized);
        QCOMPARE(Adb::fromState(devices[serials.indexOf("ZY22ABCDEF")].state).kind, Adb::ErrorKind::NoPermissions);
        QCOMPARE(Adb::fromState("recovery").kind, Adb::ErrorKind::WrongMode);
        QCOMPARE(Adb::fromState("device").kind, Adb::ErrorKind::None);
    }

    void classify_data()
    {
        QTest::addColumn<QString>("output");
        QTest::addColumn<int>("kind");
        QTest::addColumn<QString>("detail");
        // real: adb 37 on Fedora with the SM-G930F (2026-11-29)
        QTest::newRow("gone (real)") << "adb: device 'nonexist' not found\n" << int(Adb::ErrorKind::DeviceNotFound) << "adb: device 'nonexist' not found";
        QTest::newRow("unauthorized (real)")
            << "adb: device unauthorized.\nThis adb server's $ADB_VENDOR_KEYS is not set\nTry 'adb kill-server' if that seems wrong.\n"
               "Otherwise check for a confirmation dialog on your device.\n" << int(Adb::ErrorKind::Unauthorized) << "adb: device unauthorized.";
        QTest::newRow("connect refused (real)") << "failed to connect to '127.0.0.1:1': Connection refused\n" << int(Adb::ErrorKind::ConnectFailed)
            << "failed to connect to '127.0.0.1:1': Connection refused";
        QTest::newRow("pair fails (real)") << "error: protocol fault (couldn't read status message): Success\n" << int(Adb::ErrorKind::ConnectFailed)
            << "error: protocol fault (couldn't read status message): Success";
        QTest::newRow("disconnect unknown (real)") << "error: no such device '1.2.3.4:5555'\n" << int(Adb::ErrorKind::DeviceNotFound)
            << "error: no such device '1.2.3.4:5555'";
        QTest::newRow("no command (real)") << "/system/bin/sh: nosuchcmd_apm: not found\n" << int(Adb::ErrorKind::CommandNotFound)
            << "/system/bin/sh: nosuchcmd_apm: not found";
        QTest::newRow("no root (real)") << "cat: /data/system/packages.xml: Permission denied\n" << int(Adb::ErrorKind::PermissionDenied)
            << "cat: /data/system/packages.xml: Permission denied";
        QTest::newRow("daemon start (real)") << "* daemon not running; starting now at tcp:5037\n* daemon started successfully\n"
            << int(Adb::ErrorKind::None) << "";
        // as adb prints them (older adb said "error: ...")
        QTest::newRow("offline") << "adb: device offline\n" << int(Adb::ErrorKind::Offline) << "adb: device offline";
        QTest::newRow("old offline") << "error: device offline\r\n" << int(Adb::ErrorKind::Offline) << "error: device offline";
        QTest::newRow("old not found") << "error: device not found\n" << int(Adb::ErrorKind::DeviceNotFound) << "error: device not found";
        QTest::newRow("udev") << "adb: insufficient permissions for device: user in plugdev group; are your udev rules wrong?\n"
                                 "See [http://developer.android.com/tools/device.html] for more information\n"
            << int(Adb::ErrorKind::NoPermissions) << "adb: insufficient permissions for device: user in plugdev group; are your udev rules wrong?";
        QTest::newRow("several") << "adb: more than one device/emulator\n" << int(Adb::ErrorKind::MoreThanOne) << "adb: more than one device/emulator";
        QTest::newRow("old several") << "error: more than one device and emulator\n" << int(Adb::ErrorKind::MoreThanOne)
            << "error: more than one device and emulator";
        QTest::newRow("daemon failed") << "* daemon not running; starting now at tcp:5037\n* failed to start daemon\n"
                                          "adb: cannot connect to daemon\n" << int(Adb::ErrorKind::DaemonFailed) << "* failed to start daemon";
        QTest::newRow("mismatch") << "adb server version (41) doesn't match this client (39); killing...\n* daemon started successfully\n"
            << int(Adb::ErrorKind::VersionMismatch) << "adb server version (41) doesn't match this client (39); killing...";
        QTest::newRow("old top missing") << "/system/bin/sh: top: inaccessible or not found\n" << int(Adb::ErrorKind::CommandNotFound)
            << "/system/bin/sh: top: inaccessible or not found";
        QTest::newRow("pair wrong code") << "Failed: Wrong password or connection was dropped.\n" << int(Adb::ErrorKind::ConnectFailed)
            << "Failed: Wrong password or connection was dropped.";
        // normal output that only looks alarming stays normal
        QTest::newRow("dumpsys no process") << "No process found for: com.example.app\n" << int(Adb::ErrorKind::None) << "";
        QTest::newRow("log line") << "11-29 05:20:01.123  1234  1234 E Auth    : error: device unauthorized by policy\n" << int(Adb::ErrorKind::None) << "";
        QTest::newRow("top line") << " 4076 u0_a38  10 -10 3.0G 132M 112M S  0.0   3.7  ta com.example.offline\n" << int(Adb::ErrorKind::None) << "";
        QTest::newRow("connected") << "connected to 192.168.1.20:5555\n" << int(Adb::ErrorKind::None) << "";
    }
    void classify()
    {
        QFETCH(QString, output);
        QFETCH(int, kind);
        QFETCH(QString, detail);
        const Adb::Error error = Adb::classify(output);
        QCOMPARE(int(error.kind), kind);
        QCOMPARE(error.detail, detail);
        QVERIFY(Adb::describe(error).isEmpty() == !error.isError());
    }

    void deviceProblems()
    {
        QVERIFY((Adb::Error{Adb::ErrorKind::Unauthorized, ""}.isDeviceProblem()));
        QVERIFY((Adb::Error{Adb::ErrorKind::Timeout, ""}.isDeviceProblem()));
        // about one command: the console shows it, the device is fine
        QVERIFY(!(Adb::Error{Adb::ErrorKind::CommandNotFound, ""}.isDeviceProblem()));
        QVERIFY(!(Adb::Error{Adb::ErrorKind::PermissionDenied, ""}.isDeviceProblem()));
        QVERIFY(Adb::describe(Adb::fromState("recovery")).contains("recovery"));
    }

    // adb track-devices -l: the list's length in 4 hex digits, the list (real capture, serial replaced)
    void trackedLists()
    {
        const QByteArray real = "0067" "0123456789abcdef       device usb:2-1.4 product:heroltexx model:SM_G930F device:herolte transport_id:1\n";
        QCOMPARE(real.size(), 4 + 0x67);
        const QByteArray stream = real + "0000" + real;
        for (int size : {1, 3, 50, 1000})
            {
                QByteArray buffer;
                QStringList lists;
                for (int at = 0; at < stream.size(); at += size)
                    {
                        buffer += stream.mid(at, size);
                        lists += DeviceWatcher::takeLists(buffer);
                    }
                QCOMPARE(lists.size(), 3);
                QVERIFY(buffer.isEmpty());
                QCOMPARE(Adb::parseDevices(lists[0]).first().model(), QString("SM G930F"));
                QVERIFY(lists[1].isEmpty());   // unplugged: an empty list
            }
        // a message of adb's in between is skipped
        QByteArray buffer = "* daemon not running; starting now at tcp:5037\n" + real;
        QCOMPARE(DeviceWatcher::takeLists(buffer).size(), 1);
    }

#ifdef Q_OS_UNIX
    // gone while it watches (the program closed): adb is stopped, not left to Qt's warning
    void watcherClosed()
    {
        QTemporaryDir dir;
        QFile script(dir.filePath("adb"));
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.write("#!/bin/sh\nexec sleep 30\n");
        script.close();
        script.setPermissions(script.permissions() | QFile::ExeOwner);
        testutil::ProcessLeftRunning left;
        auto *watcher = new DeviceWatcher;
        watcher->start(dir.filePath("adb"));
        QTRY_VERIFY(watcher->isWatching());
        delete watcher;
        QCOMPARE(left.warnings(), 0);
    }

    void watcher()
    {
        QTemporaryDir dir;
        const auto fakeAdb = [&dir](const QString &name, const QString &body)
        {
            const QString path = dir.filePath(name);
            QFile script(path);
            if (!script.open(QIODevice::WriteOnly))
                return QString();
            script.write(("#!/bin/sh\n" + body).toUtf8());
            script.close();
            script.setPermissions(script.permissions() | QFile::ExeOwner);
            return path;
        };
        DeviceWatcher watcher;
        QSignalSpy changed(&watcher, &DeviceWatcher::devicesChanged);
        // plugged in, unplugged
        watcher.start(fakeAdb("adb", "printf '0019R58M12ABCDE\\tunauthorized\\n'\nsleep 0.3\nprintf '0000'\nexec sleep 30\n"));
        QTRY_COMPARE(changed.count(), 2);
        const auto first = changed[0][0].value<QList<Adb::Device>>();
        QCOMPARE(first.size(), 1);
        QCOMPARE(first[0].state, QString("unauthorized"));
        QVERIFY(changed[1][0].value<QList<Adb::Device>>().isEmpty());
        watcher.stop();
        QVERIFY(!watcher.isWatching());

        // an old adb without "track-devices -l": the plain form instead
        changed.clear();
        watcher.start(fakeAdb("adb-old", "if [ \"$2\" = \"-l\" ]; then echo 'Usage: adb track-devices' >&2; exit 1; fi\n"
                                         "printf '00180123456789abcdef\\tdevice\\n'\nexec sleep 30\n"));
        QTRY_COMPARE_WITH_TIMEOUT(changed.count(), 1, 5000);
        QCOMPARE(changed[0][0].value<QList<Adb::Device>>().first().serial, QString("0123456789abcdef"));

        // adb ended (its server restarted): started again by itself
        changed.clear();
        watcher.start(fakeAdb("adb-ends", "printf '0000'\n"));
        QTRY_VERIFY_WITH_TIMEOUT(changed.count() >= 2, 8000);
        watcher.stop();
    }
#endif
};

QTEST_GUILESS_MAIN(TestAdbDevices)
#include "tst_adbdevices.moc"
