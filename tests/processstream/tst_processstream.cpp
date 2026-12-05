/* ProcessList auto-update: the stream cut into frames, frames merged into the model by PID */
#include <QFile>
#include <QPersistentModelIndex>
#include <QSignalSpy>
#include <QStandardItemModel>
#include <QTemporaryDir>
#include <QSignalSpy>
#include <QTest>
#include "adbstream.h"
#include "devicesession.h"
#include "parsers.h"
#include "processlist.h"
#include "processsortfilter.h"
#include "testutil.h"
#include "toppipeline.h"
#include "topversions.h"

namespace {
const QString marker = ProcessList::frameMarker();

// the real stream: two rounds of the loop on the SM-G930F (CRLF, as adb gave it)
QString realStream()
{
    return testutil::fixture("android8_toybox073/toybox_proclist_stream.txt");
}

QStandardItemModel *parse(const QString &frame, const QString &topVersion, QObject *parent)
{
    auto *model = new QStandardItemModel(parent);
    parsers::parseTopProcessList(frame, topVersion, toppipeline::policyList, model);
    return model;
}

// pid -> the row's cells as text
QMap<QString, QStringList> byPid(const QStandardItemModel &model)
{
    QMap<QString, QStringList> rows;
    const int pid = parsers::headerIdByName(&model, "pid");
    for (int row = 0; row < model.rowCount(); ++row)
        {
            QStringList cells;
            for (int column = 0; column < model.columnCount(); ++column)
                cells << model.index(row, column).data().toString();
            rows.insert(model.index(row, pid).data().toString(), cells);
        }
    return rows;
}

int rowOfPid(const QAbstractItemModel &model, int pidColumn, const QString &pid)
{
    for (int row = 0; row < model.rowCount(); ++row)
        if (model.index(row, pidColumn).data().toString() == pid)
            return row;
    return -1;
}
}

class TestProcessStream : public QObject
{
    Q_OBJECT
private slots:
    // the monitors' stream: frames by a marker, lines, how it ended (sh in place of adb)
    void adbStreamFrames()
    {
#ifdef Q_OS_UNIX
        AdbStream stream;
        QStringList frames;
        connect(&stream, &AdbStream::frame, this, [&frames](const QString &text) { frames << text; });
        QSignalSpy stopped(&stream, &AdbStream::stopped);
        // a frame split over two writes, the marker's line ending \r\n (old adb)
        stream.start("/bin/sh", {"-c", "printf 'a\\nb'; sleep 0.2; printf '\\n__M__\\r\\nc\\n__M__\\nhalf'"}, "__M__");
        QTRY_COMPARE(stopped.count(), 1);
        QCOMPARE(frames, QStringList({"a\nb\n", "c\n"}));
        // ended by itself: its last words
        QCOMPARE(stopped[0][0].toString(), QString("half"));
#endif
    }
    void adbStreamLinesAndErrors()
    {
#ifdef Q_OS_UNIX
        AdbStream stream;
        QStringList lines;
        connect(&stream, &AdbStream::lines, this, [&lines](const QStringList &more) { lines += more; });
        QSignalSpy stopped(&stream, &AdbStream::stopped);
        stream.start("/bin/sh", {"-c", "printf 'one\\r\\ntwo\\n'; echo oops >&2; exit 3"}, QString(), AdbStream::Channels::Separate);
        QTRY_COMPARE(stopped.count(), 1);
        QCOMPARE(lines, QStringList({"one", "two"}));
        // separate channels: the complaint tells why
        QCOMPARE(stopped[0][0].toString(), QString("oops"));
        stream.start("/bin/sh", {"-c", "exit 4"}, "__M__");
        QTRY_COMPARE(stopped.count(), 2);
        QCOMPARE(stopped[1][0].toString(), QString("adb ended (exit code 4)"));
#endif
    }
    void adbStreamStops()
    {
#ifdef Q_OS_UNIX
        AdbStream stream;
        QSignalSpy stopped(&stream, &AdbStream::stopped);
        stream.start("/bin/sh", {"-c", "sleep 30"}, "__M__");
        QTRY_VERIFY(stream.isRunning());
        // started again: no stop for the old one
        stream.start("/bin/sh", {"-c", "sleep 30"}, "__M__");
        QVERIFY(stream.isRunning());
        QCOMPARE(stopped.count(), 0);
        // asked: an empty why
        stream.stop();
        QCOMPARE(stopped.count(), 1);
        QCOMPARE(stopped[0][0].toString(), QString());
        // no such program
        stream.start("/nonexistent/adb", {}, "__M__");
        QTRY_COMPARE(stopped.count(), 2);
        QVERIFY(stopped[1][0].toString().startsWith("adb did not start: "));
#endif
    }
    // gone while it runs (the program closed): the process is stopped, not left to Qt's warning
    void adbStreamClosed()
    {
#ifdef Q_OS_UNIX
        testutil::ProcessLeftRunning left;
        auto *stream = new AdbStream;
        stream->start("/bin/sh", {"-c", "sleep 30"}, "__M__");
        QTRY_VERIFY(stream->isRunning());
        delete stream;
        QCOMPARE(left.warnings(), 0);
#endif
    }

    void frames()
    {
        QString buffer = realStream();
        const QStringList whole = parsers::takeFrames(buffer, marker);
        QCOMPARE(whole.size(), 2);
        QVERIFY(buffer.isEmpty());
        QVERIFY(whole[0].startsWith("Tasks:"));
        QVERIFY(whole[1].startsWith("Tasks:"));
        QVERIFY(!whole[0].contains(marker));

        // as it comes: in pieces of any size, the marker cut in two too
        for (int size : {1, 7, 100, 4096})
            {
                QString stream = realStream();
                QString rest;
                QStringList got;
                for (int at = 0; at < stream.size(); at += size)
                    {
                        rest += stream.mid(at, size);
                        got += parsers::takeFrames(rest, marker);
                    }
                QCOMPARE(got, whole);
                QVERIFY(rest.isEmpty());
            }
        // a frame not ended yet stays for later
        QString half = "Tasks: 1 total\n  PID USER\n" + marker;
        QVERIFY(parsers::takeFrames(half, marker).isEmpty());
        half += "\r\n";
        QCOMPARE(parsers::takeFrames(half, marker), QStringList{"Tasks: 1 total\n  PID USER\n"});
    }

    void framesParse_data()
    {
        QTest::addColumn<QString>("frame");
        QTest::addColumn<QString>("topVersion");
        QString buffer = realStream();
        const QStringList real = parsers::takeFrames(buffer, marker);
        QTest::newRow("toybox 0.7.3 (real)") << real[1] << topversions::toybox073;
        QTest::newRow("busybox") << testutil::fixture("synthetic/busybox_proclist.txt") << topversions::busybox;
        QTest::newRow("old toolbox") << testutil::fixture("synthetic/old_proclist.txt") << topversions::oldEmpty;
    }
    // a frame of the loop is what Refresh gets: the same parser, the same table
    void framesParse()
    {
        QFETCH(QString, frame);
        QFETCH(QString, topVersion);
        QString stream = frame + marker + "\n" + frame + marker + "\r\n";
        const QStringList frames = parsers::takeFrames(stream, marker);
        QCOMPARE(frames.size(), 2);
        QObject owner;
        QStandardItemModel *once = parse(frame, topVersion, &owner);
        QStandardItemModel *streamed = parse(frames[1], topVersion, &owner);
        QVERIFY(once->rowCount() > 0);
        QCOMPARE(byPid(*streamed), byPid(*once));
    }

    void mergeFrames()
    {
        QString buffer = realStream();
        const QStringList frames = parsers::takeFrames(buffer, marker);
        QObject owner;
        QStandardItemModel *first = parse(frames[0], topversions::toybox073, &owner);
        QStandardItemModel *second = parse(frames[1], topversions::toybox073, &owner);
        const auto before = byPid(*first);
        const auto after = byPid(*second);
        // the recording has it all: processes that ended, new ones, changed values
        QStringList ended, started, changed;
        for (auto it = before.cbegin(); it != before.cend(); ++it)
            {
                if (!after.contains(it.key()))
                    ended << it.key();
                else if (after[it.key()] != it.value())
                    changed << it.key();
            }
        for (auto it = after.cbegin(); it != after.cend(); ++it)
            if (!before.contains(it.key()))
                started << it.key();
        QVERIFY(!ended.isEmpty());
        QVERIFY(!started.isEmpty());
        QVERIFY(!changed.isEmpty());

        QStandardItemModel model;
        QVERIFY(ProcessList::merge(&model, *first));   // empty: the columns are new
        QCOMPARE(byPid(model), before);

        // a sorted, filtered table over it, with a selected process that keeps running
        ProcessSortFilter proxy;
        proxy.setSourceModel(&model);
        const int pid = parsers::headerIdByName(&model, "pid");
        const int cpu = parsers::headerIdByName(&model, "%cpu");
        proxy.setSortKeys({{"%CPU", Qt::DescendingOrder}, {"PID", Qt::AscendingOrder}});
        const QString kept = changed.first();
        QPersistentModelIndex selected(proxy.index(rowOfPid(proxy, pid, kept), pid));
        QPersistentModelIndex inModel(model.index(rowOfPid(model, pid, kept), pid));
        QSignalSpy resets(&model, &QAbstractItemModel::modelReset);
        QSignalSpy removed(&model, &QAbstractItemModel::rowsRemoved);
        QSignalSpy inserted(&model, &QAbstractItemModel::rowsInserted);

        QVERIFY(!ProcessList::merge(&model, *second));   // same columns
        proxy.applySort();
        QCOMPARE(byPid(model), after);
        // updated in place: no reset, a remove per ended process, an insert per new one
        QCOMPARE(resets.count(), 0);
        QCOMPARE(removed.count(), ended.size());
        QCOMPARE(inserted.count(), started.size());
        // the selection follows the process, wherever the sort put it
        QVERIFY(selected.isValid());
        QCOMPARE(selected.data().toString(), kept);
        QCOMPARE(inModel.data().toString(), kept);
        for (int row = 1; row < proxy.rowCount(); ++row)
            QVERIFY(ProcessSortFilter::compareValues(proxy.index(row - 1, cpu).data().toString(),
                                                     proxy.index(row, cpu).data().toString()) >= 0);
        // the same frame again changes nothing
        QSignalSpy changes(&model, &QAbstractItemModel::dataChanged);
        QVERIFY(!ProcessList::merge(&model, *second));
        QCOMPARE(changes.count(), 0);
        // numbers stay numbers (the parser's ints), so the table sorts them as before
        QCOMPARE(model.index(0, pid).data().typeId(), QMetaType::Int);
    }

    void mergeOtherColumns()
    {
        QObject owner;
        QStandardItemModel model;
        ProcessList::merge(&model, *parse(testutil::fixture("android8_toybox073/toybox_proclist.txt"), topversions::toybox073, &owner));
        // another device, another top: the table becomes the new one
        QStandardItemModel *old = parse(testutil::fixture("synthetic/old_proclist.txt"), topversions::oldEmpty, &owner);
        QVERIFY(ProcessList::merge(&model, *old));
        QCOMPARE(byPid(model), byPid(*old));
        QCOMPARE(model.headerData(2, Qt::Horizontal).toString(), QString("CPU%"));
    }

    void streamCommands_data()
    {
        QTest::addColumn<QString>("topVersion");
        QTest::addColumn<QString>("topCommand");
        QTest::addColumn<QString>("command");
        QTest::newRow("toybox") << topversions::toybox073 << " top "
            << "while true; do  top  -n 1 -d 1 -b -o Pid,User,PR,NI,VIRT,RES,SHR,S,%CPU,%MEM,pcy,Name; echo __APM_FRAME__; sleep 3; done";
        QTest::newRow("busybox") << topversions::busybox << " busybox top "
            << "while true; do  busybox top  -n 1 -d 1 -b; echo __APM_FRAME__; sleep 3; done";
        QTest::newRow("old") << topversions::oldEmpty << " top "
            << "while true; do  top  -n 1 -d 1; echo __APM_FRAME__; sleep 3; done";
    }
    void streamCommands()
    {
        QFETCH(QString, topVersion);
        QFETCH(QString, topCommand);
        QFETCH(QString, command);
        DeviceSession session;
        session.serial = "0123456789abcdef";
        session.topVersion = topVersion;
        session.topCommand = topCommand;
        AdbClient adb;
        ProcessList list(&adb, &session);
        QCOMPARE(list.streamCommand(3), command);
        QVERIFY(list.streamCommand(0).endsWith("sleep 1; done"));
    }

#ifdef Q_OS_UNIX
    // a stand-in adb (a shell script): what it prints, the list does with
    void streaming()
    {
        QTemporaryDir dir;
        const auto fakeAdb = [&dir](const QString &name, const QString &body)
        {
            const QString path = dir.filePath(name);
            QFile script(path);
            if (!script.open(QIODevice::WriteOnly))
                return QString();
            script.write(("#!/bin/sh\n" + body).toUtf8());
            script.close();
            script.setPermissions(script.permissions() | QFile::ExeOwner);
            return path;
        };
        QFile::copy(testutil::testsDir() + "/fixtures/android8_toybox073/toybox_proclist_stream.txt", dir.filePath("stream.txt"));
        DeviceSession session;
        session.serial = "0123456789abcdef";
        session.topVersion = topversions::toybox073;
        session.topCommand = " top ";
        session.policyList = toppipeline::policyList;
        AdbClient adb;
        ProcessList list(&adb, &session);
        QSignalSpy updated(&list, &ProcessList::updated);
        QSignalSpy stopped(&list, &ProcessList::streamStopped);

        // the two rounds, then it goes on quietly until stopped
        adb.setBinary(fakeAdb("adb-stream", "cat '" + dir.filePath("stream.txt") + "'\nexec sleep 30\n"));
        list.startStreaming(3);
        QVERIFY(list.isStreaming());
        QTRY_COMPARE(updated.count(), 2);
        QCOMPARE(updated[0][0].toBool(), true);    // the first frame brings the columns
        QCOMPARE(updated[1][0].toBool(), false);
        QVERIFY(list.model()->rowCount() > 300);
        list.stopStreaming();
        QVERIFY(!list.isStreaming());
        QTest::qWait(100);
        QCOMPARE(stopped.count(), 0);   // stopped by hand: nothing to say

        // the device went away: adb's words
        adb.setBinary(fakeAdb("adb-gone", "echo \"error: device '0123456789abcdef' not found\" >&2\nexit 1\n"));
        list.startStreaming(3);
        QTRY_COMPARE(stopped.count(), 1);
        QCOMPARE(stopped[0][0].toString(), QString("error: device '0123456789abcdef' not found"));
        QVERIFY(list.model()->rowCount() > 300);   // the last list stays

        // top itself fails: its words, and the loop is stopped
        adb.setBinary(fakeAdb("adb-notop", "echo '/system/bin/sh: top: inaccessible or not found'\necho __APM_FRAME__\nexec sleep 30\n"));
        list.startStreaming(3);
        QTRY_COMPARE(stopped.count(), 2);
        QCOMPARE(stopped[1][0].toString(), QString("/system/bin/sh: top: inaccessible or not found"));
        QVERIFY(!list.isStreaming());
    }
#endif
};

QTEST_GUILESS_MAIN(TestProcessStream)
#include "tst_processstream.moc"
