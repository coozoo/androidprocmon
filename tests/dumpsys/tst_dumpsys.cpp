/* Pins legacy::parseDumpsysMeminfo / appendDumpsysRow (Dumpsys Proc meminfo section) */
#include <QStandardItemModel>
#include <QTest>
#include "legacyparsers.h"
#include "testutil.h"

namespace {
const QString dt = "28/11/2026_19:40:00";

QString runOne(const QString &output, const QString &appName, QStandardItemModel *model)
{
    QStringList log;
    legacy::DumpsysLines parsed = legacy::parseDumpsysMeminfo(output, appName, dt);
    log << QString("valid=%1").arg(parsed.valid);
    log << "headerLine: " + testutil::esc(parsed.headerLine);
    log << "dataLine:   " + testutil::esc(parsed.dataLine);
    log << QString("headerCount=%1 dataCount=%2").arg(parsed.headerLine.split(",").count()).arg(parsed.dataLine.split(",").count());
    if (parsed.valid)
        {
            legacy::appendDumpsysRow(parsed.headerLine, parsed.dataLine, model);
            QString headersList, logLine, pidcur, namecur;
            legacy::modelRowToCsv(model, model->rowCount() - 1, headersList, logLine, pidcur, namecur);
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

    void emptyOutputIsInvalid()
    {
        QVERIFY(!legacy::parseDumpsysMeminfo("", "com.example.app", dt).valid);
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
