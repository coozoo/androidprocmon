/* Pins parsers::filterLogcatLines (logcat view and filter section) */
#include <QTest>
#include "logcatentry.h"
#include "parsers.h"
#include "testutil.h"

namespace {
QList<QByteArray> rawLines()
{
    // like QProcess::readLine(): every line keeps its newline
    QList<QByteArray> lines;
    const QByteArray all = testutil::fixture("synthetic/logcat_threadtime.txt").toUtf8();
    int start = 0;
    while (start < all.size())
        {
            int nl = all.indexOf('\n', start);
            int end = nl < 0 ? all.size() : nl + 1;
            lines << all.mid(start, end - start);
            start = end;
        }
    return lines;
}
}

class TestLogcat : public QObject
{
    Q_OBJECT
private slots:
    void golden_data()
    {
        QTest::addColumn<bool>("enabled");
        QTest::addColumn<bool>("regexp");
        QTest::addColumn<QString>("condition");
        QTest::addColumn<QString>("golden");
        QTest::newRow("filter disabled") << false << true << "(.+libEGL.+\\))" << "logcat_disabled";
        QTest::newRow("simple") << true << false << "FirebaseRemoteConfig" << "logcat_simple";
        QTest::newRow("simple html chars") << true << false << "<0>" << "logcat_simple_html";
        QTest::newRow("regexp default filter") << true << true << "(.+libEGL.+\\))" << "logcat_regexp_egl";
        QTest::newRow("regexp bundle payload") << true << true << "(.+bundle.+)" << "logcat_regexp_bundle";
        QTest::newRow("regexp no group") << true << true << "libEGL" << "logcat_regexp_nogroup";
        QTest::newRow("regexp invalid") << true << true << "(" << "logcat_regexp_invalid";
        QTest::newRow("empty condition") << true << false << "" << "logcat_empty_condition";
    }
    void golden()
    {
        QFETCH(bool, enabled);
        QFETCH(bool, regexp);
        QFETCH(QString, condition);
        QFETCH(QString, golden);
        parsers::LogcatChunk c = parsers::filterLogcatLines(rawLines(), enabled, regexp, condition);
        QStringList out;
        out << "appendText: " + testutil::esc(c.appendText);
        out << "simpleMatchesHtml: " + testutil::esc(c.simpleMatchesHtml);
        for (int i = 0; i < c.regexpMatchesHtml.size(); i++)
            out << "regexp html: " + testutil::esc(c.regexpMatchesHtml[i]) << "regexp payload: " + testutil::esc(c.regexpPayloads[i]);
        APM_COMPARE_GOLDEN(golden, out.join('\n') + '\n');
    }

    // a line in its fields (threadtime, as the view asks for, and the older brief)
    void entries()
    {
        Logcat::Entry e = Logcat::parse("11-28 19:40:01.310  4321  4400 W Layout  : width <0> exceeds parent & clipped \"a\"\n");
        QVERIFY(e.valid);
        QCOMPARE(e.time, QString("11-28 19:40:01.310"));
        QCOMPARE(e.pid, 4321);
        QCOMPARE(e.tid, 4400);
        QCOMPARE(e.level, QChar('W'));
        QCOMPARE(e.tag, QString("Layout"));
        QCOMPARE(e.message, QString("width <0> exceeds parent & clipped \"a\""));
        QCOMPARE(e.levelStart, 31);
        // a message with ": " in it, a tag with spaces before the colon
        e = Logcat::parse("11-28 19:40:01.330  4321  4321 E AndroidRuntime: FATAL EXCEPTION: main");
        QCOMPARE(e.tag, QString("AndroidRuntime"));
        QCOMPARE(e.message, QString("FATAL EXCEPTION: main"));
        e = Logcat::parse("   11-28 19:40:01.330  4321  4321 E AndroidRuntime: x\r\n");
        QVERIFY(e.valid);
        QCOMPARE(e.message, QString("x"));
        // brief (older Androids' default)
        e = Logcat::parse("D/FirebaseRemoteConfig( 4321): fetch ok");
        QVERIFY(e.valid);
        QCOMPARE(e.level, QChar('D'));
        QCOMPARE(e.tag, QString("FirebaseRemoteConfig"));
        QCOMPARE(e.pid, 4321);
        QCOMPARE(e.levelStart, 0);
        // logcat's own lines
        QVERIFY(!Logcat::parse("--------- beginning of main").valid);
        QVERIFY(!Logcat::parse("").valid);
        // every line of the fixture that looks like a log line is one
        int valid = 0;
        for (const QByteArray &line : rawLines())
            valid += Logcat::parse(QString::fromUtf8(line)).valid;
        QCOMPARE(valid, 6);
    }

    void filter()
    {
        const Logcat::Entry warning = Logcat::parse("11-28 19:40:01.310  4321  4400 W Layout  : x");
        const Logcat::Entry debug = Logcat::parse("11-28 19:40:01.200  4321  4321 D FirebaseRemoteConfig: fetch ok");
        const Logcat::Entry fatal = Logcat::parse("F/libc    ( 900): Fatal signal 11");
        const Logcat::Entry own = Logcat::parse("--------- beginning of crash");
        Logcat::Filter f;
        QVERIFY(f.isEmpty());
        QVERIFY(f.matches(debug) && f.matches(own));
        f.minLevel = 'W';
        QVERIFY(!f.isEmpty());
        QVERIFY(f.matches(warning) && f.matches(fatal) && !f.matches(debug));
        QVERIFY(f.matches(own));   // logcat's own lines stay with only a level
        f.minLevel = 'V';
        f.tags = Logcat::Filter::splitTags(" firebase , libc ,");
        QCOMPARE(f.tags, (QStringList{"firebase", "libc"}));
        QVERIFY(f.matches(debug) && f.matches(fatal) && !f.matches(warning) && !f.matches(own));
        f.tags.clear();
        f.pids = {900};
        QVERIFY(f.matches(fatal) && !f.matches(debug) && !f.matches(own));
        QCOMPARE(Logcat::levelRank('A'), 5);
        QCOMPARE(Logcat::levelRank('S'), -1);
    }

    void appPids()
    {
        QCOMPARE(Logcat::parsePids("4321 4400\n", "com.example.app"), (QSet<int>{4321, 4400}));
        QCOMPARE(Logcat::parsePids("4321", "4321"), (QSet<int>{4321}));
        // old Androids: no pidof, ps instead
        const QString ps = "USER     PID   PPID  VSIZE  RSS     WCHAN    PC         NAME\n"
                           "u0_a77    4321  612   1556480 61234 ffffffff 00000000 S com.example.app\n"
                           "u0_a77    4400  612   1500000 41234 ffffffff 00000000 S com.example.app:remote\n"
                           "u0_a78    4500  612   1500000 41234 ffffffff 00000000 S com.example.application\n";
        QCOMPARE(Logcat::parsePids(ps, "com.example.app"), (QSet<int>{4321, 4400}));
        QVERIFY(Logcat::parsePids("", "com.example.app").isEmpty());
        QVERIFY(Logcat::parsePids("/system/bin/sh: pidof: not found\n", "com.example.app").isEmpty());
    }

    // was a known bug: matched lines went into appendHtml unescaped, "<0>" disappeared
    void simpleMatchIsHtmlEscaped()
    {
        parsers::LogcatChunk c = parsers::filterLogcatLines(rawLines(), true, false, "<0>");
        QVERIFY(c.simpleMatchesHtml.contains("&lt;0&gt;"));
        QVERIFY(c.simpleMatchesHtml.contains("&amp; clipped &quot;a&quot;"));
        c = parsers::filterLogcatLines(rawLines(), true, true, "(.+<0>.+)");
        QVERIFY(c.regexpMatchesHtml.value(0).contains("&lt;0&gt;"));
    }
};

QTEST_GUILESS_MAIN(TestLogcat)
#include "tst_logcat.moc"
