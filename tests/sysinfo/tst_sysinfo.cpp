/* System info: every source of the one adb command parsed into sections (the SM-G930F's real
 * output, a synthetic Android 14 phone), text and json export
 */
#include <QHashSeed>
#include <QJsonDocument>
#include <QTest>
#include "systeminfo.h"
#include "testutil.h"

class TestSysinfo : public QObject
{
    Q_OBJECT
private slots:
    void golden_data()
    {
        QTest::addColumn<QString>("fixture");
        QTest::addColumn<QString>("golden");
        QTest::newRow("SM-G930F, Android 8") << "android8_toybox073/system_info.txt" << "sysinfo_android8";
        QTest::newRow("synthetic Android 14") << "synthetic/system_info_android14.txt" << "sysinfo_android14";
    }
    void golden()
    {
        QFETCH(QString, fixture);
        QFETCH(QString, golden);
        const QList<SystemInfo::Section> sections = SystemInfo::parse(testutil::fixture(fixture));
        const QString json = QString::fromUtf8(QJsonDocument(SystemInfo::toJson(sections)).toJson(QJsonDocument::Indented));
        APM_COMPARE_GOLDEN(golden, SystemInfo::toText(sections) + "json:\n" + json);
    }

    void command()
    {
        const QString command = SystemInfo::command();
        QVERIFY(command.startsWith("m() { echo \"__APM_INFO__ $1\"; }; m props; getprop;"));
        QVERIFY(command.endsWith("m storage; df -k; m end"));
        //dumpsys complains on stderr when grep stops reading early: kept out of the output
        QVERIFY(command.contains("dumpsys SurfaceFlinger 2>/dev/null | grep"));
    }

    void sources()
    {
        const QHash<QString, QString> sources = SystemInfo::splitSources("__APM_INFO__ a\r\none\r\ntwo\r\n__APM_INFO__ b\r\n__APM_INFO__ c\nthree\n");
        QCOMPARE(sources.value("a"), QString("one\ntwo"));
        QCOMPARE(sources.value("b"), QString());
        QVERIFY(sources.contains("b"));
        QCOMPARE(sources.value("c"), QString("three\n"));
    }

    void coreNames()
    {
        QCOMPARE(SystemInfo::coreName(0x41, 0xd03), QString("Cortex-A53"));
        QCOMPARE(SystemInfo::coreName(0x41, 0xd44), QString("Cortex-X1"));
        QCOMPARE(SystemInfo::coreName(0x53, 0x001), QString("Samsung M1"));
        QCOMPARE(SystemInfo::coreName(0x41, 0xfff), QString("0x41/0xfff"));
    }

    void formats()
    {
        QCOMPARE(SystemInfo::formatKb(512), QString("512 kB"));
        QCOMPARE(SystemInfo::formatKb(1536), QString("1.5 MiB"));
        QCOMPARE(SystemInfo::formatKb(3622744), QString("3.5 GiB"));
        QCOMPARE(SystemInfo::formatKb(119018496), QString("114 GiB"));
        QCOMPARE(SystemInfo::formatUptime(3725.51), QString("01:02:05"));
        QCOMPARE(SystemInfo::formatUptime(1390973.96), QString("16 d 02:22:53"));
    }

    // Android 7 and older: toolbox df, sizes with units, no mount column of its own
    void toolboxDf()
    {
        const SystemInfo::Section storage = SystemInfo::storage(testutil::fixture("synthetic/df_toolbox.txt"));
        QStringList out;
        for (const SystemInfo::Item &item : storage.items)
            out << item.key + ": " + item.value;
        QCOMPARE(out, QStringList({"/system: 1.6 GiB used of 1.9 GiB (84%), 320 MiB free", "/data: 3.2 GiB used of 11.5 GiB (28%), 8.3 GiB free",
                                   "/storage/emulated: 3.2 GiB used of 11.5 GiB (28%), 8.3 GiB free"}));
    }

    // no "cores" source (the core list could not be read): the clusters come from cpuinfo, in core
    // order (they used to follow a QHash's order, which differs from run to run)
    void clustersWithoutCoreList()
    {
        const QHash<QString, QString> sources = SystemInfo::splitSources(testutil::fixture("android8_toybox073/system_info.txt"));
        const QMap<QString, QString> props = SystemInfo::parseProps(sources.value("props"));
        //another hash seed each time: a hash's order would show within a few rounds
        for (int round = 0; round < 20; ++round)
            {
                QHashSeed::resetRandomGlobalSeed();
                const SystemInfo::Section cpu = SystemInfo::cpu(props, sources.value("cpuinfo"), QString(), QString());
                QString clusters;
                for (const SystemInfo::Item &item : cpu.items)
                    if (item.key == "Clusters")
                        clusters = item.value;
                QCOMPARE(clusters, QString("4× Cortex-A53, 2× Samsung M1"));
            }
    }

    // a device that gave nothing for a source: no empty section
    void missingSources()
    {
        const QList<SystemInfo::Section> sections = SystemInfo::parse("__APM_INFO__ meminfo\nMemTotal: 1024 kB\n__APM_INFO__ end\n");
        QCOMPARE(sections.size(), 1);
        QCOMPARE(sections[0].title, QString("Memory"));
    }
};

QTEST_GUILESS_MAIN(TestSysinfo)
#include "tst_sysinfo.moc"
