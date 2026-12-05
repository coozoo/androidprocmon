/* Pins parsers::parseDumpsysMeminfo / appendDumpsysRow (Dumpsys Proc meminfo section) */
#include <QStandardItemModel>
#include <QTest>
#include "parsers.h"
#include "testutil.h"

namespace {
const QString dt = "28/11/2026_19:40:00";

QString runOne(const QString &output, const QString &appName, QStandardItemModel *model)
{
    QStringList log;
    parsers::DumpsysLines parsed = parsers::parseDumpsysMeminfo(output, appName, dt);
    log << QString("valid=%1").arg(parsed.valid);
    log << "headerLine: " + testutil::esc(parsed.headerLine);
    log << "dataLine:   " + testutil::esc(parsed.dataLine);
    log << QString("headerCount=%1 dataCount=%2").arg(parsed.headerLine.split(",").count()).arg(parsed.dataLine.split(",").count());
    if (parsed.valid)
        {
            parsers::appendDumpsysRow(parsed.headerLine, parsed.dataLine, model);
            QString headersList, logLine, pidcur, namecur;
            parsers::modelRowToCsv(model, model->rowCount() - 1, headersList, logLine, pidcur, namecur);
            log << "csv headers: " + testutil::esc(headersList);
            log << "csv line:    " + testutil::esc(logLine);
            log << "file: " + testutil::esc(namecur + "_" + pidcur + "_dumpsys");
        }
    return log.join('\n') + '\n';
}
}

class TestDumpsys : public QObject
{
    Q_OBJECT
private slots:
    // a column whose name is a part of another's ("GL mtrack" in "EGL mtrack", Pixel phones) has a column of its own
    void columnNamesMatchedWhole()
    {
        QStandardItemModel model;
        const QString headers = "Time,Name,pid,EGL_mtrack|Pss_Total,GL_mtrack|Pss_Total";
        parsers::appendDumpsysRow(headers, "t1,com.example.app,4321,1000,2000", &model);
        parsers::appendDumpsysRow(headers, "t2,com.example.app,4321,1100,2100", &model);
        QCOMPARE(model.columnCount(), 5);
        QCOMPARE(model.headerData(4, Qt::Horizontal).toString(), QString("GL_mtrack|Pss_Total"));
        QCOMPARE(model.index(1, 3).data().toInt(), 1100);
        QCOMPARE(model.index(1, 4).data().toInt(), 2100);
    }

    void golden_data()
    {
        QTest::addColumn<QString>("fixture");
        QTest::addColumn<QString>("appName");
        QTest::addColumn<QString>("golden");
        QTest::newRow("android8 systemui") << "android8_toybox073/dumpsys_systemui.txt" << "com.android.systemui" << "dumpsys_android8_systemui";
        QTest::newRow("android8 launcher") << "android8_toybox073/dumpsys_launcher.txt" << "com.sec.android.app.launcher" << "dumpsys_android8_launcher";
        QTest::newRow("android8 no process") << "android8_toybox073/dumpsys_noprocess.txt" << "com.nonexistent.app" << "dumpsys_android8_noprocess";
        QTest::newRow("android10") << "synthetic/dumpsys_android10.txt" << "com.example.app" << "dumpsys_android10";
        QTest::newRow("old") << "synthetic/dumpsys_old.txt" << "com.example.app" << "dumpsys_old";
        QTest::newRow("android8 system_server") << "android8_toybox073/dumpsys_system_server.txt" << "system_server" << "dumpsys_android8_system_server";
    }
    void golden()
    {
        QFETCH(QString, fixture);
        QFETCH(QString, appName);
        QFETCH(QString, golden);
        QStandardItemModel model;
        QString out = runOne(testutil::fixture(fixture), appName, &model);
        APM_COMPARE_GOLDEN(golden, out + "model:\n" + testutil::dumpModel(&model));
    }

    // system_server's meminfo has no "** MEMINFO in pid" line: the table is read from its "Pss" header
    void systemServerGivesRow()
    {
        QStandardItemModel model;
        runOne(testutil::fixture("android8_toybox073/dumpsys_system_server.txt"), "system_server", &model);
        QCOMPARE(model.rowCount(), 1);
        QStringList headers;
        for (int c = 0; c < model.columnCount(); c++)
            {
                headers << model.horizontalHeaderItem(c)->text();
            }
        QVERIFY(headers.contains("TOTAL|Pss_Total"));
        QVERIFY(!headers.contains("pid"));
        // an app's output under another name gives nothing more than before: its MEMINFO line decides
        QStandardItemModel other;
        runOne(testutil::fixture("android8_toybox073/dumpsys_systemui.txt"), "com.example.other", &other);
        QCOMPARE(other.rowCount(), 0);
    }

    // a row with more numbers than the table has columns: the numbers past the last column are left out
    void extraValuesInRowSkipped()
    {
        QString output = testutil::fixture("synthetic/dumpsys_android10.txt");
        output.replace("  Native Heap    12345    12300        0       10    14000    20480    15000     5480",
                       "  Native Heap    12345    12300        0       10    14000    20480    15000     5480     77");
        QVERIFY(output.contains("5480     77"));
        const parsers::DumpsysLines parsed = parsers::parseDumpsysMeminfo(output, "com.example.app", dt);
        QVERIFY(parsed.valid);
        const QStringList headers = parsed.headerLine.split(",");
        QCOMPARE(headers.size(), parsed.dataLine.split(",").size());
        int nativeHeap = 0;
        for (const QString &header : headers)
            {
                if (header.startsWith("Native_Heap|"))
                    {
                        nativeHeap++;
                    }
            }
        QCOMPARE(nativeHeap, 8);
        QVERIFY(headers.contains("Native_Heap|Heap_Free"));
        QVERIFY(!parsed.dataLine.contains(",77,"));
    }

    void emptyOutputIsInvalid()
    {
        QVERIFY(!parsers::parseDumpsysMeminfo("", "com.example.app", dt).valid);
    }

    // several samples into one table, like the running monitor (columns are matched by name)
    void sequenceIntoOneModel()
    {
        QStandardItemModel model;
        QString out;
        out += runOne(testutil::fixture("android8_toybox073/dumpsys_systemui.txt"), "com.android.systemui", &model);
        out += runOne(testutil::fixture("android8_toybox073/dumpsys_systemui.txt"), "com.android.systemui", &model);
        out += runOne(testutil::fixture("synthetic/dumpsys_android10.txt"), "com.android.systemui", &model);
        APM_COMPARE_GOLDEN("dumpsys_sequence", out + "model:\n" + testutil::dumpModel(&model));
    }
};

QTEST_GUILESS_MAIN(TestDumpsys)
#include "tst_dumpsys.moc"
