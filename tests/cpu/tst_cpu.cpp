/* CPU monitoring: /proc/stat load, cores, temperatures, the CPU monitor's rows and csv,
 * the thread view, the process actions and the top monitor's round loop (toybox 0.7)
 */
#include <QElapsedTimer>
#include <QProcess>
#include <QSortFilterProxyModel>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include "cpumonitor.h"
#include "cpustats.h"
#include "processactions.h"
#include "rowcap.h"
#include "shellquote.h"
#include "parsers.h"
#include "testutil.h"
#include "threadmonitor.h"
#include "topmonitor.h"
#include "topversions.h"

namespace {
//the rounds of a loop's output, without their markers
QStringList rounds(const QString &text, const QString &marker)
{
    QString buffer = text;
    return parsers::takeFrames(buffer, marker);
}

//a model that counts how often its cells are read
class CountingModel : public QStandardItemModel
{
public:
    mutable qint64 reads = 0;
    QVariant data(const QModelIndex &index, int role) const override
    {
        ++reads;
        return QStandardItemModel::data(index, role);
    }
};

QString loadsText(const QList<CpuStats::Load> &loads)
{
    QStringList lines;
    for (const CpuStats::Load &load : loads)
        {
            lines << QString("%1 total=%2 user=%3 system=%4 iowait=%5").arg(load.name).arg(load.total, 0, 'f', 2).arg(load.user, 0, 'f', 2)
                         .arg(load.system, 0, 'f', 2).arg(load.iowait, 0, 'f', 2);
        }
    return lines.join('\n') + '\n';
}
}

class TestCpu : public QObject
{
    Q_OBJECT
private slots:
    void procStatAndLoad()
    {
        const QStringList two = rounds(testutil::fixture("android8_toybox073/cpu_rounds.txt"), CpuStats::marker());
        QCOMPARE(two.size(), 2);
        const CpuStats::Round first = CpuStats::parseRound(two[0]);
        const CpuStats::Round second = CpuStats::parseRound(two[1]);
        //cpu6 and cpu7 are offline: no line in /proc/stat
        QCOMPARE(first.times.size(), 7);
        QCOMPARE(first.times[0].name, QString("cpu"));
        QCOMPARE(first.times[0].user, quint64(3193578));
        QCOMPARE(first.times[0].softirq, quint64(293828));
        QString out = "first round alone:\n" + loadsText(CpuStats::load({}, first.times));
        out += "between the rounds:\n" + loadsText(CpuStats::load(first.times, second.times));
        APM_COMPARE_GOLDEN("cpu_load_android8", out);
    }

    void loadEdgeCases()
    {
        CpuStats::Times before{"cpu0", 100, 0, 50, 850, 0, 0, 0, 0};
        CpuStats::Times after{"cpu0", 150, 0, 100, 900, 0, 0, 0, 0};
        const QList<CpuStats::Load> loads = CpuStats::load({before}, {after});
        QCOMPARE(loads[0].total, 100.0 * 100 / 150);
        QCOMPARE(loads[0].user, 100.0 * 50 / 150);
        //no time passed (the same reading twice): unknown, not 0
        QCOMPARE(CpuStats::load({after}, {after})[0].total, -1.0);
        //a core that came online meanwhile (no earlier reading)
        CpuStats::Times core1{"cpu1", 10, 0, 10, 10, 0, 0, 0, 0};
        QCOMPARE(CpuStats::load({before}, {after, core1})[1].total, -1.0);
        //counters going back (the core went offline and came back): unknown
        QCOMPARE(CpuStats::load({after}, {before})[0].total, -1.0);
    }

    void cores()
    {
        const QList<CpuStats::Core> cores = CpuStats::parseCores(testutil::fixture("android8_toybox073/cpu_rounds.txt").section(CpuStats::marker(), 0, 0));
        QCOMPARE(cores.size(), 8);
        QCOMPARE(cores[0].curKHz, qint64(962000));
        QCOMPARE(cores[4].maxKHz, qint64(2600000));
        QCOMPARE(cores[0].governor, QString("interactive"));
        QVERIFY(cores[5].online);
        QVERIFY(!cores[6].online);
        QCOMPARE(cores[6].curKHz, qint64(-1));
        QCOMPARE(cores[7].governor, QString());
    }

    void thermal()
    {
        const QList<CpuStats::Thermal> sensors = CpuStats::parseThermal(testutil::fixture("synthetic/cpu_round_thermal.txt"));
        QStringList out;
        for (const CpuStats::Thermal &sensor : sensors)
            {
                out << QString("%1 = %2 -> column %3").arg(sensor.sensor).arg(sensor.celsius).arg(CpuStats::columnName(sensor.sensor));
            }
        APM_COMPARE_GOLDEN("cpu_thermal", out.join('\n') + '\n');
    }

    // the monitor's table, csv line and chart rules over the two real rounds, and over a device with temperatures
    void monitorRounds()
    {
        AdbClient adb;
        DeviceSession session;
        CpuMonitor monitor(&adb, &session);
        monitor.setLogEnabled(false);
        QSignalSpy data(&monitor, &CpuMonitor::newData);
        QSignalSpy layout(&monitor, &CpuMonitor::layoutChanged);
        const QStringList two = rounds(testutil::fixture("android8_toybox073/cpu_rounds.txt"), CpuStats::marker());
        monitor.applyRound(two[0], "2026-11-29 10:00:00.000");
        //load needs two readings: no data yet, the cores are there
        QCOMPARE(data.count(), 0);
        QCOMPARE(layout.count(), 1);
        QString out = "after the first round:\n" + testutil::dumpModel(monitor.model());
        monitor.applyRound(two[1], "2026-11-29 10:00:02.000");
        QCOMPARE(data.count(), 1);
        //the same cores: the charts stay
        QCOMPARE(layout.count(), 1);
        out += "after the second:\n" + testutil::dumpModel(monitor.model());
        out += "headers: " + data[0][0].toString() + "\nline:    " + data[0][1].toString() + "\n";
        out += "chart rules: " + layout[0][0].toString() + "\n";
        out += "thermal rows: " + QString::number(monitor.thermalModel()->rowCount()) + "\n";

        //another device, with temperatures: new charts
        const QString synthetic = testutil::fixture("synthetic/cpu_round_thermal.txt");
        monitor.applyRound(synthetic, "2026-11-29 10:00:04.000");
        QCOMPARE(layout.count(), 2);
        out += "another device:\n" + testutil::dumpModel(monitor.model()) + testutil::dumpModel(monitor.thermalModel());
        out += "headers: " + data.last()[0].toString() + "\nline:    " + data.last()[1].toString() + "\n";
        out += "chart rules: " + layout[1][0].toString() + "\n";
        APM_COMPARE_GOLDEN("cpu_monitor_android8", out);
    }

    void streamCommand()
    {
        const QString command = CpuStats::streamCommand(3);
        QVERIFY(command.startsWith("while true; do grep '^cpu' /proc/stat;"));
        QVERIFY(command.endsWith("echo __APM_CPU__; sleep 3; done"));
        QVERIFY(CpuStats::streamCommand(0).endsWith("sleep 1; done"));
    }

    void normaliseTopRow_data()
    {
        QTest::addColumn<QString>("headers");
        QTest::addColumn<QString>("line");
        QTest::addColumn<QString>("expected");
        QTest::newRow("toybox, 8 cores") << "Time,CPU(cpu),CPU(user),CPU(sys),CPU(idle),PID,%CPU,RES,Name"
                                         << "2026-11-29 10:00:00.000,800,34,31,734,4076,12.5,135168,com.android.systemui"
                                         << "2026-11-29 10:00:00.000,100,4.3,3.9,91.8,4076,1.6,135168,com.android.systemui";
        QTest::newRow("toybox, 6 of 8 online") << "Time,CPU(cpu),CPU(user),%CPU" << "t,600,60,150" << "t,100,10,25";
        QTest::newRow("old top: percent of the device already") << "Time,CPU(User),CPU(System),PID,CPU%" << "t,5,3,123,7" << "t,5,3,123,7";
        QTest::newRow("one core") << "Time,CPU(cpu),%CPU" << "t,100,50" << "t,100,50";
        QTest::newRow("unknown cell stays") << "Time,CPU(cpu),%CPU,#THR" << "t,400,-,-1" << "t,100,-,-1";
        QTest::newRow("cells and headers differ") << "Time,CPU(cpu)" << "t,800,1" << "t,800,1";
    }
    void normaliseTopRow()
    {
        QFETCH(QString, headers);
        QFETCH(QString, line);
        QFETCH(QString, expected);
        CpuStats::normaliseTopRow(headers, line);
        QCOMPARE(line, expected);
    }

    void threadTask()
    {
        //a name with spaces and parentheses ends at the last ')'
        const ThreadStats::Task task = ThreadStats::parseTask(
            "4085 (Jit (thread) pool) S 3291 3291 0 0 -1 1077952576 23261 0 781 0 58 30 0 0 29 9 63 0 1383 3275227136 32424 "
            "18446744073709551615 1 1 0 0 0 0 4612 0 1073775864 18446744073709551615 0 0 -1 3 0 0 0 0 0 0 0 0 0 0 0 0 0");
        QCOMPARE(task.tid, qint64(4085));
        QCOMPARE(task.name, QString("Jit (thread) pool"));
        QCOMPARE(task.state, QString("S"));
        QCOMPARE(task.ticks, quint64(88));
        QCOMPARE(task.priority, 29);
        QCOMPARE(task.nice, 9);
        QCOMPARE(task.processor, 3);
        QCOMPARE(ThreadStats::parseTask("garbage").tid, qint64(-1));
        QCOMPARE(ThreadStats::parseTask("12 (short) S 1 2").tid, qint64(-1));
    }

    // /proc/stat read before and after the threads' files: the middle is their moment
    void threadLoadTiming()
    {
        const auto round = [](quint64 before, quint64 after, quint64 ticks) {
            return ThreadStats::parseRound(QString("cpu  %1 0 0 0 0 0 0 0 0 0\ncpu0 1 0 0 0 0 0 0 0 0 0\ncpu1 1 0 0 0 0 0 0 0 0 0\n"
                                                   "7 (busy) R 1 1 0 0 -1 0 0 0 0 0 %3 0 0 0 20 0 1 0 1 1 1\n"
                                                   "cpu  %2 0 0 0 0 0 0 0 0 0\n").arg(before).arg(after).arg(ticks));
        };
        QCOMPARE(round(1000, 1010, 0).cpuTotal, 1005.0);
        QCOMPARE(round(1000, 1010, 0).cpuCount, 2);
        //2 cores, 400 jiffies between the middles: one core is 200, the thread used 200 = 100%;
        //the first readings alone (1000 -> 1380) would make it 105%
        QCOMPARE(ThreadStats::load(round(1000, 1040, 0), round(1380, 1460, 200)).value(7), 100.0);
        QCOMPARE(ThreadStats::load(round(1000, 1040, 0), round(1380, 1460, 100)).value(7), 50.0);
        //one reading a round (an older output): still read
        QCOMPARE(ThreadStats::parseRound("cpu  500 0 0 0 0 0 0 0 0 0\n").cpuTotal, 500.0);
        //one thread is on one core at a time: what is above 100 is left of the timing, cut there
        QCOMPARE(ThreadStats::load(round(1000, 1000, 0), round(1400, 1400, 210)).value(7), 100.0);
    }

    void threadMonitor()
    {
        AdbClient adb;
        ThreadMonitor monitor(&adb);
        const QStringList two = rounds(testutil::fixture("android8_toybox073/threads_system_server.txt"), ThreadStats::marker());
        QCOMPARE(two.size(), 2);
        const ThreadStats::Round first = ThreadStats::parseRound(two[0]);
        QCOMPARE(first.cpuCount, 6);
        QCOMPARE(first.tasks.size(), 222);
        monitor.applyRound(two[0]);
        monitor.applyRound(two[1]);
        QString out = testutil::dumpModel(monitor.model());
        //a thread ended: its row goes
        const QString gone = QString::number(ThreadStats::parseRound(two[1]).tasks.first().tid);
        QString third = two[1];
        third.remove(QRegularExpression("\n" + gone + " \\([^\n]*"));
        monitor.applyRound(third);
        out += "after thread " + gone + " ended: rows=" + QString::number(monitor.model()->rowCount()) + "\n";
        APM_COMPARE_GOLDEN("cpu_threads_system_server", out);
        QVERIFY(ThreadStats::streamCommand(4076, 2).startsWith("while [ -d /proc/4076 ]; do"));
    }

    void processActions()
    {
        using namespace ProcessActions;
        QCOMPARE(signalCommand(4076, Signal::Terminate), QString("kill -TERM 4076"));
        QCOMPARE(signalCommand(4076, Signal::Kill), QString("kill -KILL 4076"));
        QCOMPARE(signalCommand(4076, Signal::Stop), QString("kill -STOP 4076"));
        QCOMPARE(signalCommand(4076, Signal::Continue), QString("kill -CONT 4076"));
        QCOMPARE(niceCommand(4076, 10), QString("renice -n $(( 10 - $(sed \"s/.*) //\" /proc/4076/stat | cut -d\" \" -f17) )) -p 4076"));
        QVERIFY(niceCommand(1, 50).startsWith("renice -n $(( 19 "));
        QVERIFY(niceCommand(1, -50).startsWith("renice -n $(( -20 "));
        QCOMPARE(forceStopCommand("com.example.app"), QString("am force-stop com.example.app"));
        QCOMPARE(asRoot("kill -KILL 1"), QString("if su -c true >/dev/null 2>&1; then su -c 'kill -KILL 1'; else su 0 sh -c 'kill -KILL 1'; fi"));
        // a ' inside (a folder's name) does not end su's quotes
        QCOMPARE(asRoot("ls \"/sdcard/it's\""), QString("if su -c true >/dev/null 2>&1; then su -c 'ls \"/sdcard/it'\\''s\"'; else su 0 sh -c 'ls \"/sdcard/it'\\''s\"'; fi"));
        QVERIFY(!asRoot(niceCommand(1, 0)).contains("''"));
        QCOMPARE(withExitCode("kill -TERM 1"), QString("kill -TERM 1; echo \"__APM_RC__ $?\""));

        QCOMPARE(packageOf("com.example.app"), QString("com.example.app"));
        QCOMPARE(packageOf("com.example.app:remote"), QString("com.example.app"));
        QCOMPARE(packageOf("system_server"), QString());
        QCOMPARE(packageOf("/system/bin/surfaceflinger"), QString());
        QCOMPARE(packageOf("[kworker/0:1]"), QString());
        QCOMPARE(packageOf("android.hardware.audio@2.0-service"), QString());

        QCOMPARE(packageOfFolder("/data/data/com.example.app"), QString("com.example.app"));
        QCOMPARE(packageOfFolder("/data/data/com.example.app/files/x"), QString("com.example.app"));
        QCOMPARE(packageOfFolder("/data/user/10/com.example.app/cache"), QString("com.example.app"));
        QCOMPARE(packageOfFolder("/data/user_de/0/com.example.app"), QString("com.example.app"));
        QCOMPARE(packageOfFolder("/data/data"), QString());
        QCOMPARE(packageOfFolder("/sdcard/Android/data/com.example.app"), QString());
        QCOMPARE(packageOfFolder("/data/local/tmp"), QString());
        QCOMPARE(asAppOrShell("com.example.app", "ls \"/x\""),
                 QString("if run-as 'com.example.app' true >/dev/null 2>&1; then echo __APM_RUNAS__; "
                         "exec run-as 'com.example.app' sh -c 'ls \"/x\"'; else ls \"/x\"; fi"));
    }

    // names from the device or typed go into the device's sh as one word, running nothing
    void shellQuoting_data()
    {
        QTest::addColumn<QString>("text");
        QTest::newRow("plain") << "com.android.systemui";
        QTest::newRow("quote breakout") << "x';reboot;'";
        QTest::newRow("command substitution") << "$(id) `id` ${HOME}";
        QTest::newRow("separators") << "a; b && c | d > /dev/null";
        QTest::newRow("spaces and quotes") << "it's a \"name\" with\\backslash";
        QTest::newRow("empty") << "";
    }
    void shellQuoting()
    {
#ifdef Q_OS_UNIX
        QFETCH(QString, text);
        QProcess sh;
        sh.start("/bin/sh", {"-c", "printf '%s' " + Shell::quote(text)});
        QVERIFY(sh.waitForFinished(5000));
        QCOMPARE(QString::fromUtf8(sh.readAllStandardOutput()), text);
#else
        QSKIP("needs a POSIX sh");
#endif
    }

    // the whole su command, with a stand-in su (runs sh -c), as the device's sh would run it
    void asRootRunsTheCommandAsGiven()
    {
#ifdef Q_OS_UNIX
        QTemporaryDir bin;
        QFile su(bin.path() + "/su");
        QVERIFY(su.open(QIODevice::WriteOnly));
        su.write("#!/bin/sh\n[ \"$1\" = -c ] && shift && exec /bin/sh -c \"$1\"\nexit 1\n");
        su.close();
        su.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        const QString inner = "printf '%s|' \"it's\" \"$(echo ok)\"";
        QProcess sh;
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.insert("PATH", bin.path() + ":/usr/bin:/bin");
        sh.setProcessEnvironment(env);
        sh.start("/bin/sh", {"-c", ProcessActions::asRoot(inner)});
        QVERIFY(sh.waitForFinished(5000));
        QCOMPARE(QString::fromUtf8(sh.readAllStandardOutput()), QString("it's|ok|"));
#else
        QSKIP("needs a POSIX sh");
#endif
    }

    // with a stand-in run-as: as the app where it is debuggable (the marker first), as the shell where not
    void asAppOrShellRunsTheCommandAsGiven()
    {
#ifdef Q_OS_UNIX
        QTemporaryDir bin;
        QFile runAs(bin.path() + "/run-as");
        QVERIFY(runAs.open(QIODevice::WriteOnly));
        runAs.write("#!/bin/sh\n"
                    "[ \"$1\" = com.example.debuggable ] || { echo \"run-as: package not debuggable: $1\" >&2; exit 1; }\n"
                    "[ \"$2\" = true ] && exit 0\n"
                    "[ \"$2\" = sh ] && [ \"$3\" = -c ] && APM_USER=app exec /bin/sh -c \"$4\"\n"
                    "exit 1\n");
        runAs.close();
        runAs.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.insert("PATH", bin.path() + ":/usr/bin:/bin");
        env.remove("APM_USER");
        const auto run = [&](const QString &package)
        {
            QProcess sh;
            sh.setProcessEnvironment(env);
            sh.start("/bin/sh", {"-c", ProcessActions::asAppOrShell(package, "printf '%s|' \"it's\" \"$(echo ok)\" \"${APM_USER:-shell}\"")});
            sh.waitForFinished(5000);
            return QString::fromUtf8(sh.readAllStandardOutput());
        };
        QCOMPARE(run("com.example.debuggable"), QString("__APM_RUNAS__\nit's|ok|app|"));
        QCOMPARE(run("com.example.release"), QString("it's|ok|shell|"));
        // a name that would end the quotes runs nothing of its own
        QCOMPARE(run("x'; echo pwned; '"), QString("it's|ok|shell|"));
#else
        QSKIP("needs a POSIX sh");
#endif
    }

    void ereEscape()
    {
        QCOMPARE(Shell::escapeEre("com.android.systemui"), QString("com\\.android\\.systemui"));
        QCOMPARE(Shell::escapeEre("a(b)|c[d]*+?{}^$\\"), QString("a\\(b\\)\\|c\\[d\\]\\*\\+\\?\\{\\}\\^\\$\\\\"));
    }

    // the parser asks for a row's thread count or RSS by its PID cell: only for a number
    void topQuestions()
    {
        QVERIFY(TopMonitor::isKnownQuestion("-s 0123456789abcdef shell ls /proc/4076/task|wc -l"));
        QVERIFY(TopMonitor::isKnownQuestion("-s 0123456789abcdef shell cat /proc/2345/status|grep RSS|grep -Eo '[0-9]{1,50}'"));
        QVERIFY(!TopMonitor::isKnownQuestion("-s 0123456789abcdef shell ls /proc/x;reboot/task|wc -l"));
        QVERIFY(!TopMonitor::isKnownQuestion("-s 0123456789abcdef shell ls /proc//task|wc -l"));
        QVERIFY(!TopMonitor::isKnownQuestion("-s 0123456789abcdef shell rm -rf /sdcard"));
    }

    // the monitors' tables keep the newest rows: the model keeps them as they came (the views sort a proxy)
    void rowCap()
    {
        QStandardItemModel model;
        for (const QString &time : {"2026-11-29 10:00:01.000", "2026-11-29 10:00:02.000", "2026-11-29 10:00:03.000", "2026-11-29 10:00:04.000"})
            model.appendRow({new QStandardItem(time), new QStandardItem("x")});
        RowCap::trimOldest(&model, 2);
        QCOMPARE(model.rowCount(), 2);
        QCOMPARE(model.index(0, 0).data().toString(), QString("2026-11-29 10:00:03.000"));
        QCOMPARE(model.index(1, 0).data().toString(), QString("2026-11-29 10:00:04.000"));
        RowCap::trimOldest(&model, 5);
        QCOMPARE(model.rowCount(), 2);
    }

    // a full table, sorted newest first in its view: a new row drops the oldest without reading
    // all the rows (it read 20,000 cells for every new row)
    void rowCapFullTable()
    {
        CountingModel model;
        QSortFilterProxyModel view;
        view.setSourceModel(&model);
        view.sort(0, Qt::DescendingOrder);
        const auto time = [](int i) { return QString("2026-11-29 %1").arg(i, 8, 10, QChar('0')); };
        for (int i = 0; i < RowCap::maxRows; ++i)
            model.appendRow({new QStandardItem(time(i)), new QStandardItem("x")});
        model.reads = 0;
        QElapsedTimer timer;
        timer.start();
        for (int i = RowCap::maxRows; i < RowCap::maxRows + 1000; ++i)
            {
                model.appendRow({new QStandardItem(time(i)), new QStandardItem("x")});
                RowCap::trimOldest(&model);
            }
        const qint64 ms = timer.elapsed();
        qInfo("1000 rows added to a full table in %lld ms, %lld cells read", ms, model.reads);
        QCOMPARE(model.rowCount(), RowCap::maxRows);
        QCOMPARE(model.index(0, 0).data().toString(), time(1000));
        QCOMPARE(view.index(0, 0).data().toString(), time(RowCap::maxRows + 999));
        QCOMPARE(view.index(RowCap::maxRows - 1, 0).data().toString(), time(1000));
        //the view finds each new row's place by a few comparisons; a look through all rows is 20 million
        QVERIFY2(model.reads < 200000, qPrintable(QString::number(model.reads)));
    }

    // started again with another interval: the old stream ending is no stop (the button flashed "Start")
    void restartIsNoStop()
    {
#ifdef Q_OS_UNIX
        QTemporaryDir bin;
        QFile adbScript(bin.path() + "/adb");
        QVERIFY(adbScript.open(QIODevice::WriteOnly));
        adbScript.write("#!/bin/sh\nexec sleep 30\n");
        adbScript.close();
        adbScript.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        AdbClient adb;
        adb.setBinary(bin.path() + "/adb");
        DeviceSession session;
        session.serial = "0123456789abcdef";
        CpuMonitor monitor(&adb, &session);
        QSignalSpy stopped(&monitor, &CpuMonitor::stopped);
        monitor.start(2);
        QTRY_VERIFY(monitor.isRunning());
        monitor.start(3);
        monitor.start(4);
        QVERIFY(monitor.isRunning());
        QCOMPARE(stopped.count(), 0);
        monitor.stop();
        QCOMPARE(stopped.count(), 1);
        QCOMPARE(stopped[0][0].toString(), QString());
#else
        QSKIP("needs a POSIX sh");
#endif
    }

    // gone while top runs (the program closed): adb is stopped, not left to Qt's warning
    void topMonitorClosed()
    {
#ifdef Q_OS_UNIX
        QTemporaryDir bin;
        QFile adbScript(bin.path() + "/adb");
        QVERIFY(adbScript.open(QIODevice::WriteOnly));
        // the headers' one-off questions answered at once, the stream goes on
        adbScript.write("#!/bin/sh\ncase \"$*\" in *'-n 1'*) exit 0 ;; esac\nexec sleep 30\n");
        adbScript.close();
        adbScript.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        AdbClient adb;
        adb.setBinary(bin.path() + "/adb");
        DeviceSession session;
        session.serial = "0123456789abcdef";
        session.topVersion = topversions::toybox08;
        session.topCommand = "top";
        testutil::ProcessLeftRunning left;
        auto *monitor = new TopMonitor(&adb, &session);
        QSignalSpy started(monitor, &TopMonitor::started);
        QVERIFY(monitor->start("com.example.app", "2"));
        QTRY_COMPARE(started.count(), 1);
        QTest::qWait(100);
        delete monitor;
        QCOMPARE(left.warnings(), 0);
#else
        QSKIP("needs a POSIX sh");
#endif
    }

    void processActionOutcome_data()
    {
        QTest::addColumn<QString>("output");
        QTest::addColumn<bool>("ok");
        QTest::addColumn<bool>("needsRoot");
        QTest::addColumn<bool>("noRoot");
        QTest::addColumn<bool>("gone");
        QTest::addColumn<QString>("message");
        //the SM-G930F's own words
        QTest::newRow("done") << "__APM_RC__ 0\n" << true << false << false << false << "";
        QTest::newRow("another user's process") << "__APM_RC__ 1\n/system/bin/sh: kill: 4076: Operation not permitted\n"
                                                << false << true << false << false << "/system/bin/sh: kill: 4076: Operation not permitted";
        QTest::newRow("renice of another user's") << "renice: setpriority 4076: Operation not permitted\n__APM_RC__ 1\n"
                                                  << false << true << false << false << "renice: setpriority 4076: Operation not permitted";
        QTest::newRow("ended meanwhile") << "__APM_RC__ 1\n/system/bin/sh: kill: 99999: No such process\n"
                                         << false << false << false << true << "/system/bin/sh: kill: 99999: No such process";
        QTest::newRow("no su") << "/system/bin/sh: su: not found\n__APM_RC__ 127\n" << false << false << true << false << "/system/bin/sh: su: not found";
        QTest::newRow("no answer at all") << "" << false << false << false << false << "";
    }
    void processActionOutcome()
    {
        QFETCH(QString, output);
        const ProcessActions::Outcome outcome = ProcessActions::interpret(output);
        QTEST(outcome.ok, "ok");
        QTEST(outcome.needsRoot, "needsRoot");
        QTEST(outcome.noRoot, "noRoot");
        QTEST(outcome.gone, "gone");
        QTEST(outcome.message, "message");
    }

    void topRoundLoop()
    {
        QVERIFY(TopMonitor::needsRoundLoop(topversions::toybox073));
        QVERIFY(!TopMonitor::needsRoundLoop(topversions::toybox08));
        QVERIFY(!TopMonitor::needsRoundLoop(topversions::busybox));
        QVERIFY(!TopMonitor::needsRoundLoop(topversions::oldEmpty));
        QString out;
        for (const QString &version : {topversions::toybox073, topversions::toybox08, topversions::busybox, topversions::oldEmpty})
            {
                out += "[" + version + "]\n" + TopMonitor::streamCommand(" top ", version, "com.android.systemui", "5") + "\n";
            }
        APM_COMPARE_GOLDEN("cpu_top_commands", out);
    }

    // the round loop's output: the thread count comes with the round, no adb call is made for it
    void topRoundLoopRows()
    {
        AdbClient adb;
        adb.setBinary("/nonexistent/adb");
        DeviceSession session;
        session.serial = "0123456789abcdef";
        session.topVersion = topversions::toybox073;
        session.topCommand = " top ";
        TopMonitor monitor(&adb, &session);
        monitor.setLogEnabled(false);
        monitor.setHeaders(testutil::fixture("android8_toybox073/toybox_header.txt"), testutil::fixture("android8_toybox073/toybox_totalcpu.txt"));
        QSignalSpy data(&monitor, &TopMonitor::newData);
        const QStringList two = rounds(testutil::fixture("android8_toybox073/toybox_loop_systemui.txt"), TopMonitor::roundMarker());
        QCOMPARE(two.size(), 2);
        monitor.setFilter("com.android.systemui");
        QCOMPARE(monitor.applyChunk(two[0], "2026-11-29_10:00:00.000"), 0);
        monitor.setNormalised(true);
        QCOMPARE(monitor.applyChunk(two[1], "2026-11-29_10:00:05.000"), 1);
        QString out = testutil::dumpModel(monitor.model());
        out += "chart lines (the second normalised):\n" + data[0][1].toString() + "\n" + data[1][1].toString() + "\n";
        APM_COMPARE_GOLDEN("cpu_top_round_loop", out);
    }

    // several processes: one top for all of them, a row of each a round, the charts follow one of them
    void topSeveralProcesses()
    {
        QCOMPARE(TopMonitor::processNames(" com.a, com.b,,com.a ,"), QStringList({"com.a", "com.b"}));
        QVERIFY(TopMonitor::processNames(" , ").isEmpty());
        // one name (also with a comma or spaces around): the command as it always was
        for (const QString &version : {topversions::toybox073, topversions::toybox08, topversions::busybox})
            QCOMPARE(TopMonitor::streamCommand(" top ", version, " com.android.systemui ,", "5"),
                     TopMonitor::streamCommand(" top ", version, "com.android.systemui", "5"));
        const QString names = "com.android.systemui, com.android.phone";
        const QString any = "(com\\.android\\.systemui|com\\.android\\.phone)";
        QVERIFY(TopMonitor::streamCommand(" top ", topversions::toybox08, names, "5").contains("grep --line-buffered -E '" + any + "$|user.*sys'"));
        QVERIFY(TopMonitor::streamCommand(" top ", topversions::busybox, names, "5").contains("grep --line-buffered -E '" + any + "$|usr.*sys'"));
        const QString loop = TopMonitor::streamCommand(" top ", topversions::toybox073, names, "5");
        QVERIFY(loop.contains("grep -E '" + any + "$|user.*sys'"));
        QVERIFY(loop.contains("grep -E '" + any + "$' | while read p r"));

        AdbClient adb;
        adb.setBinary("/nonexistent/adb");
        DeviceSession session;
        session.serial = "0123456789abcdef";
        session.topVersion = topversions::toybox073;
        session.topCommand = " top ";
        TopMonitor monitor(&adb, &session);
        monitor.setLogEnabled(false);
        monitor.setHeaders(testutil::fixture("android8_toybox073/toybox_header.txt"), testutil::fixture("android8_toybox073/toybox_totalcpu.txt"));
        QSignalSpy data(&monitor, &TopMonitor::newData);
        // "com.android.phone" is in the name of "com.android.phone:remote": each gets its own line
        monitor.setFilter("com.android.systemui, com.android.phone, com.android.phone:remote");
        QCOMPARE(monitor.processes(), QStringList({"com.android.systemui", "com.android.phone", "com.android.phone:remote"}));
        QCOMPARE(monitor.chartProcess(), QString("com.android.systemui"));
        const QStringList two = rounds(testutil::fixture("synthetic/toybox_loop_three.txt"), TopMonitor::roundMarker());
        QCOMPARE(two.size(), 2);
        QCOMPARE(monitor.applyChunk(two[0], "2026-11-29_10:00:00.000"), 2);
        monitor.setChartProcess("com.android.phone:remote");
        QCOMPARE(monitor.applyChunk(two[1], "2026-11-29_10:00:05.000"), 5);
        QString out = testutil::dumpModel(monitor.model());
        out += "chart lines (systemui, then phone:remote):\n";
        for (const QList<QVariant> &line : std::as_const(data))
            out += line[1].toString() + "\n";
        APM_COMPARE_GOLDEN("cpu_top_several", out);
        QCOMPARE(data.size(), 2);
        // the filter again: the chart process stays when it is still one of them, else the first
        monitor.setFilter("com.android.phone:remote, com.android.phone");
        QCOMPARE(monitor.chartProcess(), QString("com.android.phone:remote"));
        monitor.setFilter("com.android.phone");
        QCOMPARE(monitor.chartProcess(), QString("com.android.phone"));
    }
};

QTEST_GUILESS_MAIN(TestCpu)
#include "tst_cpu.moc"
