/* Pins parsers::filterLogcatLines (logcat view and filter section) */
#include <QTest>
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
