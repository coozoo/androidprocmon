/* Pins legacy::parseAdbDevices (adb devices output -> device combobox entries) */
#include <QTest>
#include "legacyparsers.h"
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
        QTest::newRow("all states") << "synthetic/adb_devices_states.txt" << "adbdevices_states";
        QTest::newRow("daemon start") << "synthetic/adb_devices_daemon_start.txt" << "adbdevices_daemon_start";
        QTest::newRow("empty") << "synthetic/adb_devices_empty.txt" << "adbdevices_empty";
        QTest::newRow("version mismatch") << "synthetic/adb_devices_version_mismatch.txt" << "adbdevices_version_mismatch";
    }
    void golden()
    {
        QFETCH(QString, fixture);
        QFETCH(QString, golden);
        const QStringList devices = legacy::parseAdbDevices(testutil::fixture(fixture));
        QStringList lines;
        lines << QString("count=%1").arg(devices.size());
        for (const QString &d : devices)
            lines << "[" + testutil::esc(d) + "]";
        APM_COMPARE_GOLDEN(golden, lines.join('\n') + '\n');
    }

    // known bug: unauthorized/offline devices are silently dropped, user gets no hint
    void bug_unauthorizedDeviceIsHidden()
    {
        const QStringList devices = legacy::parseAdbDevices(testutil::fixture("synthetic/adb_devices_states.txt"));
        QEXPECT_FAIL("", "unauthorized devices are not listed (Phase 3 adb error detection)", Continue);
        QVERIFY(devices.contains("R58M12ABCDE"));
    }
};

QTEST_GUILESS_MAIN(TestAdbDevices)
#include "tst_adbdevices.moc"
