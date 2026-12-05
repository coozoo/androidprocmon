/* ConsoleSession: one shell kept open, commands, their output, exit code and directory, interrupt, su */
#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include "consolesession.h"
#include "testutil.h"

class TestConsole : public QObject
{
    Q_OBJECT
private slots:
    void ansi()
    {
        QCOMPARE(ConsoleSession::stripAnsi("\x1b[1;32mgreen\x1b[0m plain\x1b[K"), QString("green plain"));
        QCOMPARE(ConsoleSession::stripAnsi("\x1b]0;title\x07text"), QString("text"));
        QCOMPARE(ConsoleSession::stripAnsi("no codes"), QString("no codes"));
    }

    // Tab: which folder, and the word completed from its listing (ls -1ap on the SM-G930F's /sdcard)
    void completion()
    {
        QCOMPARE(ConsoleSession::folderToList("Andr", "/sdcard"), QString("/sdcard/"));
        QCOMPARE(ConsoleSession::folderToList("Android/da", "/sdcard"), QString("/sdcard/Android/"));
        QCOMPARE(ConsoleSession::folderToList("/sys/cl", "/sdcard"), QString("/sys/"));
        QCOMPARE(ConsoleSession::folderToList("x", ""), QString("/"));
        const QString listing = "./\n../\n.face/\nAlarms/\nAndroid/\nDCIM/\nDownload/\nnotes.txt\n";
        ConsoleSession::Completion c = ConsoleSession::complete("Al", listing);
        QCOMPARE(c.word, QString("Alarms/"));
        QVERIFY(c.candidates.isEmpty());
        c = ConsoleSession::complete("D", listing);
        QCOMPARE(c.word, QString("D"));
        QCOMPARE(c.candidates, (QStringList{"DCIM/", "Download/"}));
        c = ConsoleSession::complete("Do", listing);
        QCOMPARE(c.word, QString("Download/"));
        c = ConsoleSession::complete("/sdcard/no", listing);
        QCOMPARE(c.word, QString("/sdcard/notes.txt"));
        c = ConsoleSession::complete(".f", listing);   // hidden ones only when asked for
        QCOMPARE(c.word, QString(".face/"));
        c = ConsoleSession::complete("", listing);
        QVERIFY(!c.candidates.contains(".face/"));
        c = ConsoleSession::complete("zz", listing);
        QCOMPARE(c.word, QString("zz"));
        // no such folder: ls's complaint is no match
        QVERIFY(ConsoleSession::complete("x", "ls: /nope: No such file or directory\n").candidates.isEmpty());
    }

#ifdef Q_OS_UNIX
    // a stand-in adb: "adb -s <serial> shell" is a local shell with a few commands, and no su
    void session()
    {
        QTemporaryDir dir;
        QDir().mkpath(dir.filePath("bin"));
        for (const char *tool : {"ls", "sleep", "cat", "id"})
            {
                for (const QString &place : {QString("/usr/bin/"), QString("/bin/")})
                    if (QFile::exists(place + tool))
                        {
                            QFile::link(place + tool, dir.filePath(QString("bin/") + tool));
                            break;
                        }
            }
        QDir().mkpath(dir.filePath("home/sub dir"));
        const QString adb = dir.filePath("adb");
        QFile script(adb);
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.write(("#!/bin/sh\ncd '" + dir.filePath("home") + "'\nexec env -i PATH='" + dir.filePath("bin") + "' /bin/sh\n").toUtf8());
        script.close();
        script.setPermissions(script.permissions() | QFile::ExeOwner);

        AdbClient client;
        client.setBinary(adb);
        ConsoleSession console(&client);
        console.setSerial("0123456789abcdef");
        QString out;
        connect(&console, &ConsoleSession::output, this, [&out](const QString &text) { out += text; });
        QSignalSpy finished(&console, &ConsoleSession::finished);

        // the first command is not lost (it was, when the shell had just started)
        console.run("echo first");
        QTRY_COMPARE(finished.count(), 1);
        QCOMPARE(out, QString("first\n"));
        QCOMPARE(finished[0][0].toInt(), 0);
        QCOMPARE(finished[0][1].toString(), dir.filePath("home"));

        // cd and variables stay; the exit code of each command; output without a newline at the end
        out.clear();
        console.run("cd 'sub dir'; X=42");
        console.run("printf \"$X\"");
        console.run("nosuchcommand");
        QTRY_COMPARE(finished.count(), 4);
        QCOMPARE(finished[1][1].toString(), dir.filePath("home/sub dir"));
        QCOMPARE(finished[2][0].toInt(), 0);
        QCOMPARE(finished[3][0].toInt(), 127);
        QVERIFY2(out.startsWith("42"), qPrintable(out));
        QVERIFY2(out.contains("nosuchcommand"), qPrintable(out));
        QVERIFY(!out.contains(ConsoleSession::marker()));
        QCOMPARE(console.cwd(), dir.filePath("home/sub dir"));

        // a command that does not end: interrupted, the shell starts again in the same directory
        out.clear();
        console.run("echo going; sleep 30");
        QTRY_VERIFY(out.contains("going"));
        QVERIFY(console.isBusy());
        console.interrupt();
        QVERIFY(!console.isBusy());
        console.run("pwd");
        QTRY_COMPARE(finished.count(), 5);
        QVERIFY2(out.contains(dir.filePath("home/sub dir")), qPrintable(out));

        // su asked for on a device without it
        QSignalSpy rootFailed(&console, &ConsoleSession::rootFailed);
        console.setRoot(true);
        QTRY_COMPARE(rootFailed.count(), 1);
        QVERIFY(rootFailed[0][0].toString().contains("not rooted"));
        QVERIFY(!console.isRoot());
        // and the shell goes on as it was
        out.clear();
        console.run("echo still");
        QTRY_COMPARE(finished.count(), 6);
        QCOMPARE(out, QString("still\n"));

        // the shell gone (the device went away): said
        QSignalSpy ended(&console, &ConsoleSession::ended);
        console.run("exit 3");
        QTRY_COMPARE(ended.count(), 1);
        QVERIFY(!console.isOpen());
        // and the next command starts it again
        console.run("echo again");
        QTRY_COMPARE(finished.count(), 7);
        console.stop();
        QTest::qWait(100);
        QCOMPARE(ended.count(), 1);   // stopped on purpose: nothing to say
    }

    // gone while the shell is open (the program closed): adb is stopped, not left to Qt's warning
    void sessionClosed()
    {
        QTemporaryDir dir;
        const QString adb = dir.filePath("adb");
        QFile script(adb);
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.write("#!/bin/sh\nexec /bin/sh\n");
        script.close();
        script.setPermissions(script.permissions() | QFile::ExeOwner);
        AdbClient client;
        client.setBinary(adb);
        testutil::ProcessLeftRunning left;
        auto *console = new ConsoleSession(&client);
        console->setSerial("0123456789abcdef");
        QSignalSpy finished(console, &ConsoleSession::finished);
        console->run("echo hi");
        QTRY_COMPARE(finished.count(), 1);
        QVERIFY(console->isOpen());
        delete console;
        QCOMPARE(left.warnings(), 0);
    }
#endif
};

QTEST_GUILESS_MAIN(TestConsole)
#include "tst_console.moc"
