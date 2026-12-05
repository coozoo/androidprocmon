/* Pins parsers::writeStatCSVFile (stats csv files) */
#include <QFile>
#include <QTemporaryDir>
#include <QTest>
#include <QDir>
#include "parsers.h"
#include "statscsv.h"
#include "testutil.h"

namespace {
QString readAll(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return "<missing>";
    return QString::fromUtf8(f.readAll());
}
}

class TestStatCsv : public QObject
{
    Q_OBJECT
private slots:
    void golden()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString dir = tmp.path() + "/stats/28-11-2026/";   // doesn't exist yet: writer creates it
        QStringList log;
        parsers::writeStatCSVFile(dir, "app_1_top", "t1,10", "Time,CPU");
        log << "after first:" << testutil::esc(readAll(dir + "app_1_top.csv"));
        parsers::writeStatCSVFile(dir, "app_1_top", "t2,11", "Time,CPU");
        log << "after second:" << testutil::esc(readAll(dir + "app_1_top.csv"));
        parsers::writeStatCSVFile(dir, "app_1_top", "t3,12,99", "Time,CPU,RSS");   // dumpsys can add columns on the fly
        log << "after column growth:" << testutil::esc(readAll(dir + "app_1_top.csv"));
        parsers::writeStatCSVFile(dir, "app_1_top", "t4,13", "Time,CPU");          // fewer columns: file is not touched
        log << "after column shrink:" << testutil::esc(readAll(dir + "app_1_top.csv"));
        log << QString("leftover .new file: %1").arg(QFile::exists(dir + "app_1_top.csv.new"));
        APM_COMPARE_GOLDEN("statcsv_sequence", log.join('\n') + '\n');
    }

    // rewriting the file on column growth kept the old rows on one line (fixed): each stays on its own
    void columnGrowthKeepsRows()
    {
        QTemporaryDir tmp;
        const QString dir = tmp.path() + "/";
        parsers::writeStatCSVFile(dir, "f", "t1,10", "Time,CPU");
        parsers::writeStatCSVFile(dir, "f", "t2,11", "Time,CPU");
        parsers::writeStatCSVFile(dir, "f", "t3,12,99", "Time,CPU,RSS");
        QCOMPARE(readAll(dir + "f.csv"), QString("Time,CPU,RSS\nt1,10\nt2,11\nt3,12,99\n"));
        // replaced at once (QSaveFile): no leftover beside it
        QCOMPARE(QDir(dir).entryList(QDir::Files), QStringList{"f.csv"});
    }

    // process names come from the device: one file in the run's folder whatever they are
    void fileNames()
    {
        QCOMPARE(StatsCsv::fileName("com.android.systemui_4076_top"), QString("com.android.systemui_4076_top"));
        QCOMPARE(StatsCsv::fileName("com.google.android.gms:persistent_123_top"), QString("com.google.android.gms_persistent_123_top"));
        QCOMPARE(StatsCsv::fileName("/system/bin/vold_99_top"), QString("_system_bin_vold_99_top"));
        QCOMPARE(StatsCsv::fileName("../../x"), QString("_.._x"));
        QCOMPARE(StatsCsv::fileName("..hidden"), QString("hidden"));
        QCOMPARE(StatsCsv::fileName(""), QString("_"));
    }

    // the cpu and disk csv lines: one decimal, no ".0"
    void numbers()
    {
        QCOMPARE(StatsCsv::number(12), QString("12"));
        QCOMPARE(StatsCsv::number(12.04), QString("12"));
        QCOMPARE(StatsCsv::number(12.06), QString("12.1"));
        QCOMPARE(StatsCsv::number(0.25), QString("0.3"));
        QCOMPARE(StatsCsv::number(1500.0), QString("1500"));
        QCOMPARE(StatsCsv::number(10.5), QString("10.5"));
    }
};

QTEST_GUILESS_MAIN(TestStatCsv)
#include "tst_statcsv.moc"
