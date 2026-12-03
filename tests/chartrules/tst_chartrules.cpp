/* Pins chart_rules.json against the parser output: every chart graph value for every flavor.
 * A value of -1 means the rule found no column, i.e. that chart stays empty.
 */
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardItemModel>
#include <QTest>
#include <QTemporaryDir>
#include "chartrules.h"
#include "chartrulesfile.h"
#include "parsers.h"
#include "testutil.h"
#include "toppipeline.h"
#include "topversions.h"

namespace {
QJsonArray rules(const QString &section)
{
    QFile f(testutil::testsDir() + "/../chart_rules.json");
    if (!f.open(QIODevice::ReadOnly))
        qFatal("chart_rules.json missing");
    return QJsonDocument::fromJson(f.readAll()).object()[section].toObject()["charts"].toArray();
}

QString evaluate(const QJsonArray &charts, const QList<toppipeline::CsvRow> &rows)
{
    QStringList out;
    for (int r = 0; r < rows.size(); r++)
        {
            out << QString("row %1").arg(r);
            for (const QJsonValue &chart : charts)
                {
                    for (const QJsonValue &graph : chart.toObject()["graphs"].toArray())
                        {
                            const double v = parsers::evaluateChartRule(graph.toObject()["rule"].toString(), rows[r].headersList, rows[r].logLine);
                            out << QString("  %1 / %2 = %3").arg(chart.toObject()["chart"].toString(), graph.toObject()["name"].toString()).arg(v);
                        }
                }
        }
    if (rows.isEmpty())
        out << "no rows: charts get no data";
    return out.join('\n') + '\n';
}
}

class TestChartRules : public QObject
{
    Q_OBJECT
private slots:
    void rulesFileParses()
    {
        QVERIFY(rules("toprules").size() > 0);
        QVERIFY(rules("dumpsysrules").size() > 0);
    }

    // which rules: the built-in ones, the user's force_chart_rules.json, the built-in ones when that is broken
    void rulesFile()
    {
        const QString bundled = testutil::testsDir() + "/../chart_rules.json";
        QTemporaryDir config;
        ChartRulesFile::Rules r = ChartRulesFile::load(config.path(), bundled);
        QCOMPARE(r.source, bundled);
        QVERIFY(r.warning.isEmpty());
        QVERIFY(r.top.contains("\"chart\":\"CPU\""));
        QVERIFY(r.dumpsys.contains("Pss_Total"));

        const auto write = [&config](const QString &name, const QByteArray &text)
        {
            QFile f(config.filePath(name));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(text);
        };
        write("force_chart_rules.json", R"({"toprules":{"charts":[{"chart":"Mine","graphs":[{"name":"RSS","rule":"RSS"}]}]}})");
        r = ChartRulesFile::load(config.path(), bundled);
        QCOMPARE(r.source, config.filePath("force_chart_rules.json"));
        QVERIFY(r.top.contains("Mine"));
        QVERIFY(r.warning.isEmpty());

        write("force_chart_rules.json", R"({"toprules": {"charts": [ }})");
        r = ChartRulesFile::load(config.path(), bundled);
        QCOMPARE(r.source, bundled);
        QVERIFY(r.warning.contains("force_chart_rules.json"));
        QVERIFY(r.top.contains("\"chart\":\"CPU\""));
    }

    // the copy older versions made: gone when it is the built-in one, the user's rules when it differs
    void rulesMigration()
    {
        const QString bundled = testutil::testsDir() + "/../chart_rules.json";
        QTemporaryDir config;
        QVERIFY(ChartRulesFile::migrate(config.path(), bundled).isEmpty());
        QVERIFY(QFile::copy(bundled, config.filePath("chart_rules.json")));
        QVERIFY(!ChartRulesFile::migrate(config.path(), bundled).isEmpty());
        QVERIFY(!QFile::exists(config.filePath("chart_rules.json")));
        QVERIFY(!QFile::exists(config.filePath("force_chart_rules.json")));

        QFile edited(config.filePath("chart_rules.json"));
        QVERIFY(edited.open(QIODevice::WriteOnly));
        edited.write(R"({"toprules":{"charts":[]},"dumpsysrules":{"charts":[]}})");
        edited.close();
        QVERIFY(!ChartRulesFile::migrate(config.path(), bundled).isEmpty());
        QVERIFY(!QFile::exists(config.filePath("chart_rules.json")));
        QVERIFY(QFile::exists(config.filePath("force_chart_rules.json")));
        QCOMPARE(ChartRulesFile::load(config.path(), bundled).source, config.filePath("force_chart_rules.json"));
    }

    // the built-in rules of an earlier version, never edited (Windows line ends too): gone as well
    void rulesMigrationEarlierVersion()
    {
        const QString bundled = testutil::testsDir() + "/../chart_rules.json";
        QFile earlier(testutil::testsDir() + "/fixtures/synthetic/chart_rules_0.95.json");
        QVERIFY(earlier.open(QIODevice::ReadOnly));
        const QByteArray text = earlier.readAll();
        for (const QByteArray &copy : {text, QByteArray(text).replace("\n", "\r\n")})
            {
                QTemporaryDir config;
                QFile old(config.filePath("chart_rules.json"));
                QVERIFY(old.open(QIODevice::WriteOnly));
                old.write(copy);
                old.close();
                QVERIFY(!ChartRulesFile::migrate(config.path(), bundled).isEmpty());
                QVERIFY(!QFile::exists(config.filePath("chart_rules.json")));
                QVERIFY(!QFile::exists(config.filePath("force_chart_rules.json")));
            }
    }

    void top_data()
    {
        QTest::addColumn<QString>("dir");
        QTest::addColumn<QString>("prefix");
        QTest::addColumn<QString>("stream");
        QTest::addColumn<QString>("topVersion");
        QTest::addColumn<QString>("filter");
        QTest::addColumn<QString>("golden");
        QTest::newRow("android8 toybox branch") << "android8_toybox073" << "toybox" << "toybox_stream_systemui.chunks" << topversions::toybox073 << "com.android.systemui" << "chartrules_top_android8_toybox";
        QTest::newRow("old empty version") << "synthetic" << "old" << "old_stream_app.chunks" << topversions::oldEmpty << "com.example.app" << "chartrules_top_old_empty";
        QTest::newRow("old invalid argument") << "synthetic" << "old" << "old_stream_app.chunks" << topversions::oldInvalid << "com.example.app" << "chartrules_top_old_invalid";
        QTest::newRow("busybox") << "synthetic" << "busybox" << "busybox_stream_app.chunks" << topversions::busybox << "com.example.app" << "chartrules_top_busybox";
    }
    void top()
    {
        QFETCH(QString, dir);
        QFETCH(QString, prefix);
        QFETCH(QString, stream);
        QFETCH(QString, topVersion);
        QFETCH(QString, filter);
        QFETCH(QString, golden);
        FakeRunner fake;
        fake.answers["-s 0123456789abcdef shell cat /proc/2345/status|grep RSS|grep -Eo '[0-9]{1,50}'"] = "95000\n";
        fake.answers["-s 0123456789abcdef shell ls /proc/2345/task|wc -l"] = "45\n";
        fake.answers["-s 0123456789abcdef shell ls /proc/4076/task|wc -l"] = "61\n";
        auto r = toppipeline::run(testutil::fixture(dir + "/" + prefix + "_header.txt"), testutil::fixture(dir + "/" + prefix + "_totalcpu.txt"),
                                  testutil::chunks(dir + "/" + stream), topVersion, filter, fake);
        APM_COMPARE_GOLDEN(golden, evaluate(rules("toprules"), r.rows));
    }

    void dumpsys_data()
    {
        QTest::addColumn<QString>("fixture");
        QTest::addColumn<QString>("appName");
        QTest::addColumn<QString>("golden");
        QTest::newRow("android8 systemui") << "android8_toybox073/dumpsys_systemui.txt" << "com.android.systemui" << "chartrules_dumpsys_android8";
        QTest::newRow("android10") << "synthetic/dumpsys_android10.txt" << "com.example.app" << "chartrules_dumpsys_android10";
        QTest::newRow("old") << "synthetic/dumpsys_old.txt" << "com.example.app" << "chartrules_dumpsys_old";
    }
    void dumpsys()
    {
        QFETCH(QString, fixture);
        QFETCH(QString, appName);
        QFETCH(QString, golden);
        QStandardItemModel model;
        parsers::DumpsysLines parsed = parsers::parseDumpsysMeminfo(testutil::fixture(fixture), appName, "28/11/2026_19:40:00");
        QVERIFY(parsed.valid);
        parsers::appendDumpsysRow(parsed.headerLine, parsed.dataLine, &model);
        toppipeline::CsvRow row;
        QString pidcur, namecur;
        parsers::modelRowToCsv(&model, 0, row.headersList, row.logLine, pidcur, namecur);
        APM_COMPARE_GOLDEN(golden, evaluate(rules("dumpsysrules"), {row}));
    }

    // the rule arithmetic: in double, sums before divisions, a missing value or a division by 0 is a gap (-1)
    void ruleArithmetic()
    {
        QCOMPARE(parsers::evaluateChartRule("A\\+B", "A,B", "1.6,2.6"), 4.2);
        QCOMPARE(parsers::evaluateChartRule("A\\/B", "A,B", "3,4"), 0.75);
        QCOMPARE(parsers::evaluateChartRule("A\\+B\\/C", "A,B,C", "1,2,4"), 0.75);
        QCOMPARE(parsers::evaluateChartRule("A\\/B\\+C", "A,B,C", "6,1,2"), 2.0);
        QCOMPARE(parsers::evaluateChartRule("A\\/B", "A,B", "0,4"), 0.0);
        QCOMPARE(parsers::evaluateChartRule("A\\/100", "A", "50"), 0.5);
        QCOMPARE(parsers::evaluateChartRule("X\\|A\\+B", "A,B", "1,2"), 3.0);
        QCOMPARE(parsers::evaluateChartRule("A\\+X", "A,B", "1,2"), -1.0);
        QCOMPARE(parsers::evaluateChartRule("A\\/B", "A,B", "1,0"), -1.0);
    }
};

QTEST_GUILESS_MAIN(TestChartRules)
#include "tst_chartrules.moc"
