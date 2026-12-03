/* Pins the top monitor: headers, streaming chunks, csv/chart lines */
#include <QStandardItemModel>
#include <QTest>
#include "testutil.h"
#include "toppipeline.h"
#include "topversions.h"

class TestTopMonitor : public QObject
{
    Q_OBJECT
private slots:
    // the csv file is named after the PID column, not busybox's PPID next to it
    void csvNamedAfterPid()
    {
        QStandardItemModel model(1, 4);
        model.setHorizontalHeaderLabels({"PID", "PPID", "Name", "%CPU"});
        model.setItem(0, 0, new QStandardItem("2345"));
        model.setItem(0, 1, new QStandardItem("612"));
        model.setItem(0, 2, new QStandardItem("com.example.app"));
        model.setItem(0, 3, new QStandardItem("1.2"));
        QString headers, line, pid, name;
        parsers::modelRowToCsv(&model, 0, headers, line, pid, name);
        QCOMPARE(pid, QString("2345"));
        QCOMPARE(name, QString("com.example.app"));
    }

    void golden_data()
    {
        QTest::addColumn<QString>("dir");
        QTest::addColumn<QString>("prefix");
        QTest::addColumn<QString>("stream");
        QTest::addColumn<QString>("topVersion");
        QTest::addColumn<QString>("filter");
        QTest::addColumn<bool>("perLine");
        QTest::addColumn<QString>("golden");
        QTest::newRow("android8 toybox branch") << "android8_toybox073" << "toybox" << "toybox_stream_systemui.chunks"
                                                << topversions::toybox073 << "com.android.systemui" << false << "topmonitor_android8_toybox";
        QTest::newRow("android8 toybox branch per line") << "android8_toybox073" << "toybox" << "toybox_stream_systemui.chunks"
                                                         << topversions::toybox073 << "com.android.systemui" << true << "topmonitor_android8_toybox_perline";
        QTest::newRow("old empty version") << "synthetic" << "old" << "old_stream_app.chunks"
                                           << topversions::oldEmpty << "com.example.app" << false << "topmonitor_old_empty";
        QTest::newRow("old invalid argument") << "synthetic" << "old" << "old_stream_app.chunks"
                                              << topversions::oldInvalid << "com.example.app" << false << "topmonitor_old_invalid";
        QTest::newRow("busybox") << "synthetic" << "busybox" << "busybox_stream_app.chunks"
                                 << topversions::busybox << "com.example.app" << false << "topmonitor_busybox";
    }
    void golden()
    {
        QFETCH(QString, dir);
        QFETCH(QString, prefix);
        QFETCH(QString, stream);
        QFETCH(QString, topVersion);
        QFETCH(QString, filter);
        QFETCH(bool, perLine);
        QFETCH(QString, golden);
        FakeRunner fake;
        // busybox monitor asks /proc for RSS and thread count of the pid on every row
        fake.answers["-s 0123456789abcdef shell cat /proc/2345/status|grep RSS|grep -Eo '[0-9]{1,50}'"] = "95000\n";
        fake.answers["-s 0123456789abcdef shell ls /proc/2345/task|wc -l"] = "45\n";
        fake.answers["-s 0123456789abcdef shell ls /proc/4076/task|wc -l"] = "61\n";
        QStringList chunks = testutil::chunks(dir + "/" + stream);
        if (perLine)
            chunks = toppipeline::perLine(chunks);
        toppipeline::Result r = toppipeline::run(testutil::fixture(dir + "/" + prefix + "_header.txt"),
                                                 testutil::fixture(dir + "/" + prefix + "_totalcpu.txt"),
                                                 chunks, topVersion, filter, fake);
        APM_COMPARE_GOLDEN(golden, r.log);
    }

    // the same stream must give the same rows however QProcess splits it
    void chunkingDoesNotChangeRows()
    {
        FakeRunner a, b;
        a.answers["-s 0123456789abcdef shell ls /proc/4076/task|wc -l"] = "61\n";
        b.answers = a.answers;
        const QString dir = "android8_toybox073/";
        const QStringList chunks = testutil::chunks(dir + "toybox_stream_systemui.chunks");
        auto whole = toppipeline::run(testutil::fixture(dir + "toybox_header.txt"), testutil::fixture(dir + "toybox_totalcpu.txt"),
                                      chunks, topversions::toybox073, "com.android.systemui", a);
        auto lines = toppipeline::run(testutil::fixture(dir + "toybox_header.txt"), testutil::fixture(dir + "toybox_totalcpu.txt"),
                                      toppipeline::perLine(chunks), topversions::toybox073, "com.android.systemui", b);
        QCOMPARE(lines.rows.size(), whole.rows.size());
        for (int i = 0; i < whole.rows.size(); i++)
            {
                // the time column differs (one dt per chunk), compare the rest
                QCOMPARE(lines.rows[i].headersList, whole.rows[i].headersList);
                QCOMPARE(lines.rows[i].logLine.section(',', 1), whole.rows[i].logLine.section(',', 1));
            }
    }
};

QTEST_GUILESS_MAIN(TestTopMonitor)
#include "tst_topmonitor.moc"
