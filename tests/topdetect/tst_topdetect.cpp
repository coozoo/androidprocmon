/* Pins parsers::detectTop (which top binary and options adbViewer uses for a device) */
#include <QTest>
#include "fakerunner.h"
#include "parsers.h"
#include "testutil.h"
#include "topversions.h"

namespace {
const QString S = "0123456789abcdef";
const QString newCmd = "-s " + S + " shell top --version 2>&1|grep -iv unrecognized|head -1";
const QString busyboxCmd = "-s " + S + " shell busybox top --version 2>&1|grep -iv unrecognized|head -1";
const QString oldCmd = "-s " + S + " shell top --version";
}

class TestTopDetect : public QObject
{
    Q_OBJECT
private:
    QString runCase(const QString &sdk, const QString &currentTopCommand, const QMap<QString, QString> &answers)
    {
        FakeRunner fake;
        fake.answers = answers;
        parsers::TopDetection d = parsers::detectTop(S, sdk, currentTopCommand, fake.runner());
        QStringList lines;
        lines << "sdk=" + sdk << "currentTopCommand=[" + currentTopCommand + "]";
        lines << "topVersion=[" + testutil::esc(d.topVersion) + "]";
        lines << "topCommand=[" + d.topCommand + "]";
        lines << "adb calls:" << fake.calls;
        return lines.join('\n') + '\n';
    }

private slots:
    void golden_data()
    {
        QTest::addColumn<QString>("sdk");
        QTest::addColumn<QString>("current");
        QTest::addColumn<QString>("newOut");
        QTest::addColumn<QString>("busyboxOut");
        QTest::addColumn<QString>("oldOut");
        QTest::addColumn<QString>("golden");
        // real answers of the SM-G930F (what executeADBCommand returns, with trailing newline)
        QTest::newRow("android8 toybox073 no busybox (real)") << "26" << "" << "toybox 0.7.3--android\n"
                                                             << "/system/bin/sh: busybox: not found\n" << "" << "topdetect_android8_real";
        QTest::newRow("toybox073 with busybox") << "26" << "" << "toybox 0.7.3--android\n" << topversions::busybox + "\n" << "" << "topdetect_toybox073_busybox";
        QTest::newRow("toybox08") << "29" << "" << topversions::toybox08 + "\n" << "" << "" << "topdetect_toybox08";
        QTest::newRow("old empty version") << "23" << "" << "" << "" << "" << "topdetect_old_empty";
        QTest::newRow("old invalid argument") << "23" << "" << "" << "" << "Invalid argument \"--version\".\nUsage: top [ -m max_procs ] [ -n iterations ] [ -d delay ] [ -s sort_column ] [ -t ] [ -h ]\n" << "topdetect_old_invalid";
        QTest::newRow("sdk empty (getprop failed)") << "" << "" << "" << "" << "" << "topdetect_sdk_empty";
        QTest::newRow("stale busybox command kept") << "26" << " busybox top " << "toybox 0.7.3--android\n"
                                                   << "" << "" << "topdetect_stale_command";
    }
    void golden()
    {
        QFETCH(QString, sdk);
        QFETCH(QString, current);
        QFETCH(QString, newOut);
        QFETCH(QString, busyboxOut);
        QFETCH(QString, oldOut);
        QFETCH(QString, golden);
        QMap<QString, QString> answers;
        answers[newCmd] = newOut;
        answers[busyboxCmd] = busyboxOut;
        answers[oldCmd] = oldOut;
        APM_COMPARE_GOLDEN(golden, runCase(sdk, current, answers));
    }

    // regression: on toybox 0.7.x without busybox the error "busybox: not found" contained "busybox",
    // so busybox was "detected" and every top command failed (SM-G930F: empty process list)
    void missingBusyboxStaysToybox()
    {
        FakeRunner fake;
        fake.answers[newCmd] = "toybox 0.7.3--android\n";
        fake.answers[busyboxCmd] = "/system/bin/sh: busybox: not found\n";
        parsers::TopDetection d = parsers::detectTop(S, "26", "", fake.runner());
        QCOMPARE(d.topCommand, QString(" top "));
        QCOMPARE(d.topVersion, QString("toybox 0.7.3--android"));
    }

    // regression: topCommand of a previous device survived when detection didn't set it
    void noStaleTopCommandFromPreviousDevice()
    {
        FakeRunner fake;
        fake.answers[newCmd] = "toybox 0.7.3--android\n";
        fake.answers[busyboxCmd] = "";   // probe printed nothing: topCommand is not assigned
        parsers::TopDetection d = parsers::detectTop(S, "26", " busybox top ", fake.runner());
        QCOMPARE(d.topCommand, QString(" top "));
    }
};

QTEST_GUILESS_MAIN(TestTopDetect)
#include "tst_topdetect.moc"
