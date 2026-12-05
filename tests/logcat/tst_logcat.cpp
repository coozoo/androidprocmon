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

    // the highlighter colours a line by scan(): the same level, place, tag and crash as parse() finds
    void scanIsParse_data()
    {
        QTest::addColumn<QString>("line");
        const QStringList levels{"V", "D", "I", "W", "E", "F", "A"};
        for (const QString &level : levels)
            {
                QTest::newRow(qPrintable("threadtime " + level)) << "11-28 19:40:01.310  4321  4400 " + level + " Layout  : width <0> & \"a\"";
                QTest::newRow(qPrintable("brief " + level)) << level + "/FirebaseRemoteConfig( 4321): fetch ok";
            }
        int n = 0;
        for (const char *file : {"logcat_threadtime.txt", "logcat_restart.txt"})
            for (const QString &line : testutil::fixture(QString("synthetic/") + file).split('\n'))
                QTest::newRow(qPrintable(QString("%1 line %2").arg(file).arg(++n))) << line;
        const QStringList odd{
            "   11-28 19:40:01.330  4321  4321 E AndroidRuntime: FATAL EXCEPTION: main",
            "\t11-28 19:40:01.330\t4321\t4321\tE\tAndroidRuntime\t: x",
            "11-28 19:40:01.330  4321  4321 E ActivityManager: ANR in com.example.app",
            "11-28 19:40:01.330  4321  4321 E   : no tag",
            "11-28 19:40:01.330  4321  4321 E : no tag either",
            "11-28 19:40:01.330  4321  4321 E Tag : a: b: c",
            "11-28 19:40:01.330  4321  4321 E My Tag  :x : y",
            "11-28 19:40:01.330  4321  4321 E Tag:no space after the colon",
            "11-28 19:40:01.330  4321  4321 E Tag: ",
            "11-28 19:40:01.330  4321  4321 EE Tag: two letters",
            "11-28 19:40:01.330  4321  4321 S Tag: silent is no level",
            "11-28 19:40:01.330  4321 E Tag: no tid",
            "11-28 19:40:01  4321  4321 E Tag: no milliseconds",
            "111-28 19:40:01.330  4321  4321 E Tag: three digits",
            "11-28 19:40:01.330  4321  4321 E",
            "11-28 19:40:01.330  4321  4321 e Tag: lower case",
            "11-28 19:40:01.330  4321  4321 E Tag: line\r",
            "11-28 19:40:01.330  4321  4321 E Tag: line\rin the middle",
            "11-28 19:40:01.330  4321  4321 E Tag: \u00e9t\u00e9 \u2028 separator",
            "11-28 19:40:01.330  \u0663\u0663  4321 E Tag: arabic digits",
            "11-28\u00a019:40:01.330  4321  4321 E Tag: no-break space",
            "F/libc    ( 900): Fatal signal 11",
            "E/AndroidRuntime(  612): FATAL EXCEPTION: main",
            "W/Tag(with(parens)( 12): x",
            "W/Tag(12):x",
            "W/Tag (12): x",
            "W/(12): no tag",
            "W/Tag( 12 ): space after the pid",
            "W/Tag(): no pid",
            "  I/ActivityManager(  612): Start proc com.example.app for activity",
            "--------- beginning of main",
            "",
            "random text",
        };
        for (int i = 0; i < odd.size(); i++)
            QTest::newRow(qPrintable("odd " + QString::number(i))) << odd[i];
    }
    void scanIsParse()
    {
        QFETCH(QString, line);
        const Logcat::Entry parsed = Logcat::parse(line);
        const Logcat::Entry scanned = Logcat::scan(line);
        QCOMPARE(scanned.valid, parsed.valid);
        QCOMPARE(scanned.level, parsed.level);
        QCOMPARE(scanned.levelStart, parsed.levelStart);
        QCOMPARE(scanned.tag, parsed.tag);
        QCOMPARE(scanned.message, parsed.message);
        QCOMPARE(Logcat::isCrash(scanned), Logcat::isCrash(parsed));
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

    // what the system says about an app: started (also its other processes), died, killed, crashed, not responding
    void appEvents()
    {
        using Kind = Logcat::AppEvent::Kind;
        const auto event = [](const QString &line, const QString &package = "com.example.app") {
            const Logcat::AppEvent e = Logcat::appEvent(Logcat::parse(line), package);
            return QString::number(int(e.kind)) + " " + QString::number(e.pid);
        };
        const auto is = [](Kind kind, int pid) { return QString::number(int(kind)) + " " + QString::number(pid); };
        QStringList fixture;
        for (const QString &line : testutil::fixture("synthetic/logcat_restart.txt").split('\n', Qt::SkipEmptyParts))
            fixture << event(line);
        QCOMPARE(fixture, (QStringList{is(Kind::Started, 4321), is(Kind::None, -1), is(Kind::None, -1), is(Kind::None, -1),
                                       is(Kind::Crashed, 4321), is(Kind::None, -1), is(Kind::None, -1), is(Kind::None, -1),
                                       is(Kind::Died, 4321), is(Kind::Started, 4500), is(Kind::None, -1),
                                       is(Kind::None, -1),  // com.example.application is another app
                                       is(Kind::None, -1), is(Kind::NotResponding, -1), is(Kind::None, -1), is(Kind::None, -1)}));
        // its other processes, the older Androids' words, the phone's own (SM-G930F)
        QCOMPARE(event("12-01 12:40:21.741  3631  7801 I ActivityManager: Start proc 1379:com.google.android.googlequicksearchbox:train/u0a76 for service x",
                       "com.google.android.googlequicksearchbox"), is(Kind::Started, 1379));
        QCOMPARE(event("I/ActivityManager(  612): Start proc com.example.app for activity com.example.app/.Main: pid=4321 uid=10077 gids={50077}"),
                 is(Kind::Started, 4321));
        QCOMPARE(event("12-01 12:40:21.745  3631  4409 I ActivityManager: Killing 32406:com.example.app/u0a108 (adj 902): empty for 2041s"),
                 is(Kind::Died, 32406));
        // a native crash
        QCOMPARE(event("11-28 19:40:05.000  4600  4600 F DEBUG   : pid: 4321, tid: 4400, name: RenderThread  >>> com.example.app <<<"),
                 is(Kind::Crashed, 4321));
        // the name elsewhere in the line, another tag: nothing
        QCOMPARE(event("11-28 19:40:05.000  4076  4076 I ActivityManager: Displayed com.example.app/.Main: +300ms"), is(Kind::None, -1));
        QCOMPARE(event("11-28 19:40:05.000  4321  4321 E Main    : Process: com.example.app, PID: 4321"), is(Kind::None, -1));
        QCOMPARE(event("--------- beginning of crash"), is(Kind::None, -1));
    }

    void crashLines()
    {
        QStringList crash;
        for (const QString &line : testutil::fixture("synthetic/logcat_restart.txt").split('\n', Qt::SkipEmptyParts))
            if (Logcat::isCrash(Logcat::parse(line)))
                crash << Logcat::parse(line).message.left(12);
        QCOMPARE(crash, (QStringList{"FATAL EXCEPT", "Process: com", "java.lang.Il", "\tat com.exam", "ANR in com.e", "pid: 4600, t"}));
        // AndroidRuntime's own lines when a tool starts are not
        QVERIFY(!Logcat::isCrash(Logcat::parse("12-01 10:34:29.135 28817 28817 D AndroidRuntime: >>>>>> START com.android.internal.os.RuntimeInit uid 2000 <<<<<<")));
        QVERIFY(!Logcat::isCrash(Logcat::parse("12-01 10:34:29.135 28817 28817 E Main: x")));
    }

    // an app followed: its processes, and the system's lines about it
    void filterOfAnApp()
    {
        Logcat::Filter f;
        f.package = "com.example.app";
        QVERIFY(!f.isEmpty());
        f.pids = {-2};
        QStringList shown;
        for (const QString &line : testutil::fixture("synthetic/logcat_restart.txt").split('\n', Qt::SkipEmptyParts))
            if (f.matches(Logcat::parse(line)))
                shown << Logcat::parse(line).message.left(12);
        QCOMPARE(shown, (QStringList{"Start proc 4", "Process: com", "Process com.", "Start proc 4", "ANR in com.e"}));
        QVERIFY(!f.matches(Logcat::parse("--------- beginning of crash")));
        f.minLevel = 'E';
        QVERIFY(!f.matches(Logcat::parse("11-28 19:40:01.123  4076  4090 I ActivityManager: Start proc 4321:com.example.app/u0a77 for activity")));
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

    // was a known bug: the filters file was split at the first comma, so "\d{1,3},true" came back
    // as "\d{1" with the flag "3}", and a line without a comma read past the end
    void savedFilters_data()
    {
        QTest::addColumn<QString>("line");
        QTest::addColumn<bool>("added");
        QTest::addColumn<QString>("text");
        QTest::addColumn<bool>("regexp");
        QTest::newRow("plain") << "FirebaseRemoteConfig,false" << true << "FirebaseRemoteConfig" << false;
        QTest::newRow("regexp") << "(.+libEGL.+\\)),true" << true << "(.+libEGL.+\\))" << true;
        QTest::newRow("commas in it") << "\\d{1,3},(a|b),true" << true << "\\d{1,3},(a|b)" << true;
        QTest::newRow("crlf") << "Gcm,true\r" << true << "Gcm" << true;
        QTest::newRow("no flag") << "Gcm" << true << "Gcm" << false;
        QTest::newRow("empty") << "" << false << "" << false;
        QTest::newRow("only cr") << "\r" << false << "" << false;
        QTest::newRow("only a flag") << ",true" << false << "" << true;
    }
    void savedFilters()
    {
        QFETCH(QString, line);
        QFETCH(bool, added);
        QFETCH(QString, text);
        QFETCH(bool, regexp);
        QString gotText;
        bool gotRegexp = false;
        QCOMPARE(Logcat::parseSavedFilter(line, gotText, gotRegexp), added);
        if (added)
            {
                QCOMPARE(gotText, text);
                QCOMPARE(gotRegexp, regexp);
            }
    }
};

QTEST_GUILESS_MAIN(TestLogcat)
#include "tst_logcat.moc"
