/* Pins parsers::writeStatCSVFile (stats csv files) */
#include <QFile>
#include <QTemporaryDir>
#include <QTest>
#include "parsers.h"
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

    // known bug: rewriting the file on column growth drops the newlines between old rows
    void bug_columnGrowthJoinsOldRows()
    {
        QTemporaryDir tmp;
        const QString dir = tmp.path() + "/";
        parsers::writeStatCSVFile(dir, "f", "t1,10", "Time,CPU");
        parsers::writeStatCSVFile(dir, "f", "t2,11", "Time,CPU");
        parsers::writeStatCSVFile(dir, "f", "t3,12,99", "Time,CPU,RSS");
        const QStringList lines = readAll(dir + "f.csv").split('\n', Qt::SkipEmptyParts);
        QEXPECT_FAIL("", "old rows are concatenated when columns grow", Continue);
        QCOMPARE(lines.size(), 4);
    }
};

QTEST_GUILESS_MAIN(TestStatCsv)
#include "tst_statcsv.moc"
