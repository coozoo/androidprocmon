/* UI smoke test: the whole main container (adb viewer, console, charts) against a fake adb.
 *
 * Pins the wiring the parser tests can't see: which adb commands each action sends, what ends up
 * in the tables, the csv files and the charts. Widgets are found by objectName, so moving them
 * between classes doesn't touch this test; renaming one does.
 *
 * tests/fakeadb/fakeadb.py plays a toybox 0.8 device (Android 10) with the recorded fixtures.
 */
#include <QApplication>
#include <QMainWindow>
#include <cmath>
#include <QCheckBox>
#include <QComboBox>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QHeaderView>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QScopeGuard>
#include <QSettings>
#include <QScrollArea>
#include <QScrollBar>
#include <QSignalSpy>
#include <QSortFilterProxyModel>
#include <QSpinBox>
#include <QStackedWidget>
#include <QStandardItemModel>
#include <QTableView>
#include <QTemporaryDir>
#include <QTest>
#include <QTextBlock>
#include <QTextDocumentFragment>
#include <QTextLayout>
#include <QToolButton>
#include "chartmanager.h"
#include "chartrealtime.h"
#include "maincontainer.h"
#include "cpumonitorview.h"
#include "processlistview.h"
#include "logcatview.h"
#include "adbexecute.h"
#include <QMenu>
#include <QClipboard>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTabWidget>
#include <QTreeWidget>
#include <QMessageBox>
#include <QInputDialog>
#include <QDialogButtonBox>
#include <QTimer>
#include "threadsdialog.h"
#include "filesview.h"
#include "screencaptureview.h"
#include "filebrowserview.h"
#include "logcatentry.h"
#include <QSplitter>
#include "wifidialog.h"
#include "adbviewer.h"
#include "processsortfilter.h"
#include "settingswindow.h"
#include "testutil.h"

namespace {
// timestamps of the running clock
QString normalize(QString s)
{
    s.replace(QRegularExpression("\\d{4}-\\d\\d-\\d\\d \\d\\d:\\d\\d:\\d\\d\\.\\d{3}"), "<dt>");
    return s;
}
}

class TestUi : public QObject
{
    Q_OBJECT
private:
    QTemporaryDir tmp;
    QWidget host;
    mainContainer *container = nullptr;

    template<typename T> T *w(const char *name)
    {
        T *widget = container->findChild<T *>(name);
        if (!widget)
            qFatal("no widget %s", name);
        return widget;
    }
    QString logPath() const { return tmp.path() + "/adb.log"; }
    // adb invocations since the last call, in order, duplicates removed
    QString devicesPath() { return tmp.path() + "/devices.txt"; }
    // the device list and the chosen device's version and top are asked without blocking the window: answered
    // once adbViewer asks no more
    void settle()
    {
        QVERIFY(QTest::qWaitFor([this] { return !container->adbViewer_cont->isAskingDevice(); }, 10000));
    }
    void refreshDevices()
    {
        QTest::mouseClick(w<QToolButton>("refreshDevicesButton"), Qt::LeftButton);
        settle();
    }
    QString takeAdbCalls()
    {
        // the top monitor asks for thread counts without waiting: its last questions are in the log once answered
        if (container)
            {
                QTest::qWaitFor([this] { return !container->adbViewer_cont->isAskingDevice(); }, 10000);
                QTest::qWaitFor([this] { return !container->adbViewer_cont->topMonitorView->monitor->hasPendingQuestions(); }, 5000);
            }
        QFile f(logPath());
        QStringList calls;
        if (f.open(QIODevice::ReadOnly))
            {
                for (const QString &line : QString::fromUtf8(f.readAll()).split('\n', Qt::SkipEmptyParts))
                    // the device watcher runs all the time, started when it suits the event loop
                    if (!calls.contains(line) && !line.startsWith("track-devices"))
                        calls << line;
                f.close();
                f.remove();
            }
        return "adb calls:\n" + calls.join('\n') + '\n';
    }
    // the rows as the table shows them (sorted, filtered), the items as the model has them
    QString dumpTable(const char *name, int maxRows)
    {
        QAbstractItemModel *shown = w<QTableView>(name)->model();
        auto *proxy = qobject_cast<QSortFilterProxyModel *>(shown);
        auto *model = qobject_cast<QStandardItemModel *>(proxy ? proxy->sourceModel() : shown);
        QStandardItemModel copy;
        for (int c = 0; c < model->columnCount(); c++)
            copy.setHorizontalHeaderItem(c, model->horizontalHeaderItem(c) ? model->horizontalHeaderItem(c)->clone() : nullptr);
        for (int r = 0; r < qMin(maxRows, shown->rowCount()); r++)
            {
                const int source = proxy ? proxy->mapToSource(proxy->index(r, 0)).row() : r;
                for (int c = 0; c < model->columnCount(); c++)
                    if (model->item(source, c))
                        copy.setItem(r, c, model->item(source, c)->clone());
            }
        return normalize(testutil::dumpModel(&copy));
    }
    QString dumpCharts(const char *name)
    {
        QStringList out;
        out << QString("charts=%1").arg(w<chartManager>(name)->listCharts.count());
        for (chartRealTime *chart : w<chartManager>(name)->listCharts)
            {
                out << "chart " + chart->chartTitle();
                for (int g = 0; g < chart->customPlot->graphCount(); g++)
                    {
                        QCPGraph *graph = chart->customPlot->graph(g);
                        out << QString("  %1: points=%2 first=%3").arg(graph->name()).arg(graph->data()->size() > 0 ? "yes" : "no")
                                   .arg(graph->data()->size() > 0 ? QString::number(graph->data()->begin()->value) : "-");
                    }
            }
        return out.join('\n') + '\n';
    }
    QString csvFile(const QString &suffix)
    {
        QDirIterator it(tmp.path() + "/home/androidprocmon/stats", QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext())
            {
                const QString path = it.next();
                if (path.endsWith(suffix))
                    {
                        QFile f(path);
                        if (!f.open(QIODevice::ReadOnly))
                            return "<unreadable>";
                        // first three lines: header and two rows
                        const QStringList lines = QString::fromUtf8(f.readAll()).split('\n');
                        return QFileInfo(path).fileName() + ":\n" + normalize(lines.mid(0, 3).join('\n')) + '\n';
                    }
            }
        return "<no csv " + suffix + ">\n";
    }

private slots:
    void initTestCase()
    {
        QVERIFY(tmp.isValid());
        qputenv("HOME", (tmp.path() + "/home").toUtf8());
        qputenv("XDG_CONFIG_HOME", (tmp.path() + "/config").toUtf8());
        qputenv("FAKEADB_FIXTURES", (testutil::testsDir() + "/fixtures").toUtf8());
        qputenv("FAKEADB_LOG", logPath().toUtf8());
        qputenv("FAKEADB_DEVICES", devicesPath().toUtf8());
        // settings as main.cpp sets them up, in the temporary folder, adb pointing to the fake
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, tmp.path() + "/settings");
        QApplication::setOrganizationName("ini");
        QApplication::setApplicationName("androidprocmon");
        QSettings().setValue("adbPath", testutil::testsDir() + "/fakeadb/fakeadb.py");

        container = new mainContainer(&host);
        settle();
    }

    void startup()
    {
        QStringList out;
        QComboBox *devices = w<QComboBox>("deviceCombo");
        out << QString("devices=%1 current=[%2]").arg(devices->count()).arg(devices->currentText());
        out << "version label: " + w<QLabel>("androidVersionLabel")->text();
        out << "sdk label: " + w<QLabel>("androidSdkLabel")->text();
        out << "logcat filter: [" + w<QComboBox>("logcatFilterCombo")->currentText() + "] regexp="
                   + QString::number(w<QCheckBox>("logcatRegexpCheck")->isChecked());
        APM_COMPARE_GOLDEN("ui_startup", out.join('\n') + '\n' + takeAdbCalls());
    }

    void processList()
    {
        QTest::mouseClick(w<QPushButton>("processListRefreshButton"), Qt::LeftButton);
        // Refresh does not block the window: the rows come when top has answered
        QTRY_VERIFY(w<QTableView>("processListTable")->model()->rowCount() > 0);
        APM_COMPARE_GOLDEN("ui_proclist", dumpTable("processListTable", 5) + takeAdbCalls());
    }

    // numbers sort as numbers, Shift+click adds a column, the filter, a refresh keeps it all
    void processListSortFilter()
    {
        auto *table = w<QTableView>("processListTable");
        QHeaderView *header = table->horizontalHeader();
        // a header never shown takes its first press for the start of moving a column:
        // moving is not what is tested here
        header->setSectionsMovable(false);
        const auto click = [header](int column, Qt::KeyboardModifiers modifiers = Qt::NoModifier)
        {
            // two clicks on one place in a double-click's time are a double-click
            QTest::qWait(QApplication::doubleClickInterval() + 50);
            const int x = header->sectionViewportPosition(column) + header->sectionSize(column) / 2;
            QTest::mouseClick(header->viewport(), Qt::LeftButton, modifiers, QPoint(x, header->height() / 2));
        };
        const auto column = [table](const QString &name)
        {
            for (int c = 0; c < table->model()->columnCount(); c++)
                if (table->model()->headerData(c, Qt::Horizontal).toString().startsWith(name))
                    return c;
            return -1;
        };
        const auto state = [&](const QString &step)
        {
            QStringList headers;
            for (int c = 0; c < table->model()->columnCount(); c++)
                headers << table->model()->headerData(c, Qt::Horizontal).toString();
            return "--- " + step + "\nheaders: " + headers.join(" | ") + "\nindicator: "
                   + QString::number(header->sortIndicatorSection()) + (header->sortIndicatorOrder() == Qt::AscendingOrder ? " up" : " down")
                   + "\ncount: " + w<QLabel>("processListCountLabel")->text() + "\n" + dumpTable("processListTable", 6);
        };
        QString out;
        click(column("RES"));
        click(column("RES"));
        out += state("RES, twice: largest first");
        click(column("%CPU"));
        out += state("%CPU");
        click(column("USER"));
        click(column("%CPU"), Qt::ShiftModifier);
        click(column("%CPU"), Qt::ShiftModifier);
        out += state("USER, then Shift+%CPU twice: by user, busiest first in each");
        w<QLineEdit>("processListFilterEdit")->setText("SYSTEM");
        out += state("filter SYSTEM");
        // the rows stay while top runs again: wait for its answer
        QSignalSpy refreshed(container->findChild<ProcessListView *>()->processList, &ProcessList::updated);
        QTest::mouseClick(w<QPushButton>("processListRefreshButton"), Qt::LeftButton);
        QTRY_COMPARE(refreshed.count(), 1);
        out += state("refreshed: the same sort and filter");
        w<QLineEdit>("processListFilterEdit")->clear();
        click(column("USER"), Qt::ShiftModifier);
        click(column("USER"), Qt::ShiftModifier);
        out += state("Shift+USER twice: down, then left out");
        out += "saved: " + QSettings().value("processList/sort").toString() + "\n";
        // back to the device's order for the next tests
        QSettings().remove("processList/sort");
        qobject_cast<ProcessSortFilter *>(table->model())->setSortKeys({});
        header->setSortIndicator(-1, Qt::AscendingOrder);
        header->setSectionsMovable(true);
        APM_COMPARE_GOLDEN("ui_proclist_sort", out + takeAdbCalls());
    }

    // Auto: one adb stream, the table updated in place - sort, selection and scroll stay
    void processListAutoUpdate()
    {
        auto *view = container->findChild<ProcessListView *>();
        auto *table = w<QTableView>("processListTable");
        auto *proxy = qobject_cast<ProcessSortFilter *>(table->model());
        QSignalSpy updated(view->processList, &ProcessList::updated);
        // off again whatever happens: the stream would run into the next tests
        const auto off = qScopeGuard([&] {
            w<QCheckBox>("processListAutoCheck")->setChecked(false);
            proxy->setSortKeys({});
            takeAdbCalls();
        });
        w<QSpinBox>("processListIntervalSpin")->setValue(3);
        takeAdbCalls();
        w<QCheckBox>("processListAutoCheck")->setChecked(true);
        QVERIFY(!w<QPushButton>("processListRefreshButton")->isEnabled());
        QTRY_VERIFY(updated.count() >= 2);

        proxy->setSortKeys({{"%CPU", Qt::DescendingOrder}, {"PID", Qt::AscendingOrder}});
        table->resize(600, 300);
        const int pidColumn = view->processList->headerIdByName("pid");
        // init: in every frame (a process that ends would take its selection along)
        const QString selectedPid = "1";
        int selectedRow = -1;
        for (int row = 0; row < proxy->rowCount(); ++row)
            if (proxy->index(row, pidColumn).data().toString() == selectedPid)
                selectedRow = row;
        QVERIFY(selectedRow >= 0);
        // not selectRow: it reads the keyboard's modifiers, and the Shift of the clicks before may linger
        table->selectionModel()->setCurrentIndex(proxy->index(selectedRow, pidColumn),
                                                 QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
        table->verticalScrollBar()->setValue(20);
        const int scroll = table->verticalScrollBar()->value();
        const int seen = updated.count();
        QTRY_VERIFY(updated.count() >= seen + 3);
        // the same process selected, the view where it was, still sorted
        const QModelIndexList selected = table->selectionModel()->selectedRows(pidColumn);
        QCOMPARE(selected.size(), 1);
        QCOMPARE(selected.first().data().toString(), selectedPid);
        QCOMPARE(table->verticalScrollBar()->value(), scroll);
        const int cpu = view->processList->headerIdByName("%cpu");
        for (int row = 1; row < proxy->rowCount(); ++row)
            QVERIFY(ProcessSortFilter::compareValues(proxy->index(row - 1, cpu).data().toString(),
                                                     proxy->index(row, cpu).data().toString()) >= 0);
        // only the first frame brought columns
        for (int i = 1; i < updated.count(); ++i)
            QCOMPARE(updated[i][0].toBool(), false);

        // another pause: started again; off: stopped, Refresh back
        QStringList calls;
        const auto moreCalls = [&] {
            for (const QString &line : takeAdbCalls().split('\n', Qt::SkipEmptyParts).mid(1))
                if (!calls.contains(line))
                    calls << line;
            return calls.join('\n');
        };
        moreCalls();
        w<QSpinBox>("processListIntervalSpin")->setValue(5);
        QTRY_VERIFY(view->processList->isStreaming());
        QTRY_VERIFY(moreCalls().contains("sleep 5"));
        // devices read again (the list empty for a moment, all within the click): paused without
        // a device - never "-s  shell while..." - and still on, running again for the device
        refreshDevices();
        QVERIFY(w<QCheckBox>("processListAutoCheck")->isChecked());
        QVERIFY(view->processList->isStreaming());
        QTRY_VERIFY(moreCalls().contains("-s 0123456789abcdef shell top --version"));
        QVERIFY(!calls.join('\n').contains("-s  shell while"));
        w<QCheckBox>("processListAutoCheck")->setChecked(false);
        QVERIFY(!view->processList->isStreaming());
        QVERIFY(w<QPushButton>("processListRefreshButton")->isEnabled());
        moreCalls();
        APM_COMPARE_GOLDEN("ui_proclist_auto", "adb calls:\n" + calls.join('\n') + '\n');
    }

    // the log view: level, tag, app filters, pause, search, buffers, clear, save, focus mode
    void logcatView()
    {
        auto *view = container->findChild<LogcatView *>();
        QPlainTextEdit *all = w<QPlainTextEdit>("logcatAllText");
        const auto shown = [all] {
            QStringList tags;
            for (const QString &line : all->toPlainText().split('\n'))
                {
                    const Logcat::Entry e = Logcat::parse(line);
                    tags << (e.valid ? QString(e.level) + "/" + e.tag : QString("-"));
                }
            return tags.join(' ');
        };
        all->clear();
        takeAdbCalls();
        // the calls as they come (a fake adb logs itself once it has started)
        QStringList calls;
        const auto collect = [&] {
            for (const QString &line : takeAdbCalls().split('\n', Qt::SkipEmptyParts).mid(1))
                if (!calls.contains(line))
                    calls << line;
            return calls.join('\n');
        };
        w<QCheckBox>("logcatEnableCheck")->click();
        QTRY_VERIFY_WITH_TIMEOUT(all->toPlainText().contains("FATAL EXCEPTION"), 10000);
        QStringList out;
        out << "all: " + shown();
        auto *level = w<QComboBox>("logcatLevelCombo");
        level->setCurrentIndex(level->findData("W"));
        out << "warning up: " + shown();
        level->setCurrentIndex(level->findData("V"));
        const QString everything = shown();
        // the tags apply once the typing stops (each key drew the whole log again)
        w<QLineEdit>("logcatTagEdit")->setText("gcm, egl");
        out << "tags typed, not applied yet: " + QString::number(shown() == everything);
        QTRY_VERIFY(shown() != everything);
        out << "tags gcm, egl: " + shown();
        w<QLineEdit>("logcatTagEdit")->clear();
        QTRY_COMPARE(shown(), everything);
        // an app: its processes asked for (the fake phone runs com.example.app as 4321)
        w<QLineEdit>("logcatAppEdit")->setText("com.example.app");
        QMetaObject::invokeMethod(w<QLineEdit>("logcatAppEdit"), "returnPressed");
        QTRY_VERIFY(w<QLineEdit>("logcatAppEdit")->toolTip().contains("PID 4321"));
        out << "app com.example.app: " + shown();
        w<QLineEdit>("logcatAppEdit")->clear();
        QTRY_COMPARE(shown(), everything);
        // paused: the view stays as it is until it goes on
        w<QToolButton>("logcatPauseButton")->click();
        level->setCurrentIndex(level->findData("E"));
        out << "paused, error up: " + shown();
        w<QToolButton>("logcatPauseButton")->click();
        out << "going on: " + shown();
        level->setCurrentIndex(level->findData("V"));
        // search
        w<QLineEdit>("logcatSearchEdit")->setText("BUNDLE");
        w<QToolButton>("logcatSearchNextButton")->click();
        out << "search BUNDLE: [" + all->textCursor().selectedText() + "] red=" + QString::number(w<QLineEdit>("logcatSearchEdit")->styleSheet().contains("ffd0d0"));
        w<QLineEdit>("logcatSearchEdit")->setText("nothing like it");
        w<QToolButton>("logcatSearchNextButton")->click();
        out << "search nothing: red=" + QString::number(w<QLineEdit>("logcatSearchEdit")->styleSheet().contains("ffd0d0"));
        w<QLineEdit>("logcatSearchEdit")->clear();
        // saved into the data folder
        const QString dataFolder = tmp.path() + "/logcatdata";
        QSettings().setValue("statsDir", dataFolder);
        w<QToolButton>("logcatSaveButton")->click();
        QDirIterator saved(dataFolder, {"logcat_*.txt"}, QDir::Files, QDirIterator::Subdirectories);
        QVERIFY(saved.hasNext());
        QFile file(saved.next());
        QVERIFY(file.open(QIODevice::ReadOnly));
        out << "saved has the log: " + QString::number(file.readAll().contains("FATAL EXCEPTION"));
        QSettings().remove("statsDir");
        // another buffer: logcat started again, still on
        auto *buffer = w<QComboBox>("logcatBufferCombo");
        buffer->setCurrentIndex(buffer->findData("crash"));
        QTRY_VERIFY(view->proc->state() == QProcess::Running);
        QTRY_VERIFY(collect().contains("-b crash"));
        out << "crash buffer: enabled=" + QString::number(w<QCheckBox>("logcatEnableCheck")->isChecked());
        buffer->setCurrentIndex(0);
        // the device's log cleared
        w<QToolButton>("logcatClearDeviceButton")->click();
        QTRY_VERIFY(collect().contains("logcat -c"));
        // focus mode: only the log, a button in its corner brings the controls back
        w<QToolButton>("logcatFocusButton")->click();
        out << "focus: controls " + QString::number(view->controls_widget->isVisibleTo(view)) + ", filter section "
               + QString::number(view->filterSection_widget->isVisibleTo(view)) + ", corner button " + QString::number(view->unfocus_toolbutton->isVisibleTo(view));
        view->unfocus_toolbutton->click();
        out << "back: controls " + QString::number(view->controls_widget->isVisibleTo(view)) + ", filter section "
               + QString::number(view->filterSection_widget->isVisibleTo(view));
        out << "splitter panes: " + QString::number(w<QSplitter>("logcatSplitter")->count());
        w<QCheckBox>("logcatEnableCheck")->click();
        QTRY_VERIFY(view->proc->state() == QProcess::NotRunning);
        collect();
        calls.sort();
        APM_COMPARE_GOLDEN("ui_logcat_view", out.join('\n') + "\nadb calls (sorted):\n" + calls.join('\n') + '\n');
    }

    // console: tabs with shells of their own, history, Tab completion, Ctrl+C, Ctrl+L, snippets, find, save
    void consoleTools()
    {
        auto *console = container->findChild<adbExecute *>();
        QStringList out;
        const auto key = [](QWidget *widget, int k, Qt::KeyboardModifiers modifiers = Qt::NoModifier) { QTest::keyClick(widget, Qt::Key(k), modifiers); };
        // a second tab: its own shell, its own folder
        console->newTab_toolbutton->click();
        QCOMPARE(console->tabs->count(), 2);
        ConsoleTab *second = console->currentTab();
        second->input_lineedit->setText("cd /tmp");
        second->execute_pushbutton->click();
        second->input_lineedit->setText("pwd");
        second->execute_pushbutton->click();
        QTRY_VERIFY(second->output_plaintextedit->toPlainText().contains(":/tmp $ pwd\n/tmp"));
        console->tabs->setCurrentIndex(0);
        ConsoleTab *first = console->currentTab();
        first->input_lineedit->setText("pwd");
        first->execute_pushbutton->click();
        QTRY_VERIFY(first->output_plaintextedit->toPlainText().contains("$ pwd\n/\n"));
        out << "tabs: first in / , second in /tmp";

        // history: Up the newest first, Down back to what was being typed
        first->input_lineedit->setText("typing");
        key(first->input_lineedit, Qt::Key_Up);
        out << "up: " + first->input_lineedit->text();
        key(first->input_lineedit, Qt::Key_Up);
        out << "up: " + first->input_lineedit->text();
        key(first->input_lineedit, Qt::Key_Down);
        key(first->input_lineedit, Qt::Key_Down);
        out << "down, down: " + first->input_lineedit->text();

        // Tab: paths on the device (the fake one's /sdcard)
        first->input_lineedit->setText("ls /sdcard/Al");
        key(first->input_lineedit, Qt::Key_Tab);
        QTRY_COMPARE(first->input_lineedit->text(), QString("ls /sdcard/Alarms/"));
        first->input_lineedit->setText("ls /sdcard/D");
        key(first->input_lineedit, Qt::Key_Tab);
        QTRY_VERIFY(first->output_plaintextedit->toPlainText().contains("DCIM/  Download/"));
        out << "tab: " + first->input_lineedit->text() + " (DCIM/  Download/ listed)";

        // Ctrl+C stops a command that does not end; the next one runs
        first->input_lineedit->setText("echo sleeping; sleep 30");
        first->execute_pushbutton->click();
        QTRY_VERIFY(first->output_plaintextedit->toPlainText().contains("sleeping"));
        key(first->input_lineedit, Qt::Key_C, Qt::ControlModifier);
        first->input_lineedit->setText("echo awake");
        first->execute_pushbutton->click();
        QTRY_VERIFY(first->output_plaintextedit->toPlainText().contains("\nawake"));
        out << "ctrl+c: " + QString::number(first->output_plaintextedit->toPlainText().contains("^C (the shell started again in /)"));

        // find, then save
        console->find_lineedit->setText("awake");
        QMetaObject::invokeMethod(console->find_lineedit, "returnPressed");
        out << "find awake: [" + first->output_plaintextedit->textCursor().selectedText() + "]";
        const QString dataFolder = tmp.path() + "/consoledata";
        QSettings().setValue("statsDir", dataFolder);
        console->save_toolbutton->click();
        QDirIterator saved(dataFolder, {"console_*.txt"}, QDir::Files, QDirIterator::Subdirectories);
        QVERIFY(saved.hasNext());
        QFile file(saved.next());
        QVERIFY(file.open(QIODevice::ReadOnly));
        out << "saved has it: " + QString::number(file.readAll().contains("awake"));
        QSettings().remove("statsDir");

        // Ctrl+L
        key(first->input_lineedit, Qt::Key_L, Qt::ControlModifier);
        out << "ctrl+l: empty " + QString::number(first->output_plaintextedit->toPlainText().isEmpty());

        // a snippet goes into the command line
        QMenu *menu = console->snippets_toolbutton->menu();
        QMetaObject::invokeMethod(menu, "aboutToShow");
        for (QAction *action : menu->actions())
            if (action->text() == "Force-stop an app")
                action->trigger();
        out << "snippet: [" + first->input_lineedit->text() + "] of " + QString::number(menu->actions().size());
        first->input_lineedit->clear();

        // a tab closed; the last one stays
        console->tabs->tabCloseRequested(1);
        console->tabs->tabCloseRequested(0);
        out << "tabs left: " + QString::number(console->tabs->count());
        QStringList calls = takeAdbCalls().split('\n', Qt::SkipEmptyParts).mid(1);
        calls.sort();
        APM_COMPARE_GOLDEN("ui_console_tools", out.join('\n') + "\nadb calls (sorted):\n" + calls.join('\n') + '\n');
    }

    // the process list's menu: what a task manager does (the fake device answers as the SM-G930F without root)
    void processActions()
    {
        QTableView *table = w<QTableView>("processListTable");
        QTest::mouseClick(w<QPushButton>("processListRefreshButton"), Qt::LeftButton);
        QTRY_VERIFY(table->model()->rowCount() > 0);
        w<QLineEdit>("processListFilterEdit")->clear();
        table->resize(800, 600);
        auto *view = container->findChild<ProcessListView *>();
        const int nameColumn = view->processList->headerIdByName("name");
        QLineEdit *status = w<QLineEdit>("processListStatusEdit");
        takeAdbCalls();
        QStringList out;
        // right click on the process, then the menu's entries one after another (a submenu opens with Right)
        const auto menu = [&](const QString &name, const QStringList &path) {
            int row = -1;
            for (int r = 0; r < table->model()->rowCount(); ++r)
                if (table->model()->index(r, nameColumn).data().toString() == name)
                    row = r;
            QVERIFY(row >= 0);
            table->scrollTo(table->model()->index(row, 0));
            const QPoint at = table->visualRect(table->model()->index(row, nameColumn)).center();
            for (int i = 0; i < path.size(); ++i)
                QTimer::singleShot(300 * (i + 1), this, [path, i]() {
                    auto *popup = qobject_cast<QMenu *>(QApplication::activePopupWidget());
                    if (!popup)
                        return;
                    for (QAction *action : popup->actions())
                        if (action->text() == path[i])
                            {
                                popup->setActiveAction(action);
                                QTest::keyClick(popup, i + 1 < path.size() ? Qt::Key_Right : Qt::Key_Return);
                                return;
                            }
                    popup->close();
                });
            status->clear();
            emit table->customContextMenuRequested(at);
        };
        const auto said = [&](const QString &what) {
            QTRY_VERIFY_WITH_TIMEOUT(!status->text().isEmpty(), 5000);
            out << what + ": " + status->text();
        };
        menu("com.android.systemui", {"Kill"});
        said("kill another user's process");
        menu("com.android.systemui", {"Force-stop app"});
        said("force-stop");
        menu("com.android.systemui", {"Priority", "Low (nice 10)"});
        said("priority");
        menu("com.android.systemui", {"As root (su)"});
        menu("com.android.systemui", {"Pause"});
        said("pause as root without su");
        menu("com.android.systemui", {"As root (su)"});
        out << "as root after: " + QString::number(view->actionsAsRoot());
        // a part of Android: asked first, nothing done on No
        QTimer::singleShot(1200, this, []() {
            if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget()))
                {
                    box->button(QMessageBox::No)->click();
                }
        });
        menu("system_server", {"End (terminate)"});
        QTest::qWait(2000);
        out << "system_server status: [" + status->text() + "]";
        // Threads...: a window of its own, the busiest first
        menu("system_server", {"Threads..."});
        ThreadsDialog *dialog = nullptr;
        QTRY_VERIFY_WITH_TIMEOUT((dialog = [] {
            for (QWidget *top : QApplication::topLevelWidgets())
                if (auto *d = qobject_cast<ThreadsDialog *>(top))
                    return d;
            return static_cast<ThreadsDialog *>(nullptr);
        }()) != nullptr, 3000);
        QAbstractItemModel *threads = dialog->threads_tableview->model();
        QTRY_VERIFY_WITH_TIMEOUT(!threads->index(0, 3).data().toString().isEmpty(), 5000);
        out << "threads: " + dialog->windowTitle() + " rows=" + QString::number(threads->rowCount());
        out << QString("busiest: %1 %2 %3%").arg(threads->index(0, 0).data().toString(), threads->index(0, 1).data().toString(),
                                                threads->index(0, 3).data().toString());
        out << "status: " + dialog->status_label->text();
        dialog->close();
        QTRY_VERIFY(!dialog->monitor->isRunning());
        QStringList calls;
        for (const QString &line : takeAdbCalls().split('\n', Qt::SkipEmptyParts))
            // the list is read again after every action
            if (!line.contains(" top ") && !calls.contains(line))
                calls << line;
        APM_COMPARE_GOLDEN("ui_process_actions", out.join('\n') + '\n' + calls.join('\n') + '\n');
    }

    // the CPU tab: the device's cores, the load from two readings, charts made for its cores, cpu.csv
    void cpuMonitor()
    {
        auto *cores = w<QTableView>("cpuCoresTable")->model();
        w<QPushButton>("cpuStartStopButton")->click();
        QTRY_VERIFY_WITH_TIMEOUT(cores->rowCount() > 0 && !cores->index(0, 2).data().toString().isEmpty(), 10000);
        QCOMPARE(w<QPushButton>("cpuStartStopButton")->text(), QString("Stop"));
        w<QPushButton>("cpuStartStopButton")->click();
        QTRY_COMPARE_WITH_TIMEOUT(w<QPushButton>("cpuStartStopButton")->text(), QString("Start"), 5000);
        // a tall window: the tables get the height, the toolbar keeps to its row at the top
        {
            DeviceSession session;
            CpuMonitorView tall(container->adbViewer_cont->adbClient(), &session);
            tall.resize(900, 1600);
            tall.show();
            QVERIFY(QTest::qWaitForWindowExposed(&tall));
            auto *start = tall.findChild<QPushButton *>("cpuStartStopButton");
            QVERIFY2(start->y() < 20, qPrintable(QString::number(start->y())));
        }
        QString out = dumpTable("cpuCoresTable", 9);
        out += "thermal: label shown=" + QString::number(!w<QLabel>("cpuThermalLabel")->isHidden())
               + " status=[" + w<QLabel>("cpuStatusLabel")->text() + "]\n";
        out += csvFile("cpu.csv");
        out += dumpCharts("cpuCharts");
        APM_COMPARE_GOLDEN("ui_cpu", out + takeAdbCalls());
    }

    // the Device tab: read when it is seen, a tree of sections; copy, save as json
    void systemInfo()
    {
        takeAdbCalls();
        auto *tabs = container->findChild<QTabWidget *>("adbviewer_tabWidget");
        QTreeWidget *tree = w<QTreeWidget>("sysinfoTree");
        // not read before it is seen
        QCOMPARE(tree->topLevelItemCount(), 0);
        QTRY_COMPARE(w<QComboBox>("deviceCombo")->currentText(), QString("0123456789abcdef"));
        // seen: the window is on screen for this test only (the others work with it hidden)
        host.show();
        const auto hide = qScopeGuard([this] { host.hide(); });
        QVERIFY(QTest::qWaitForWindowExposed(&host));
        tabs->setCurrentWidget(container->adbViewer_cont->systemInfoView);
        QTRY_VERIFY_WITH_TIMEOUT(tree->topLevelItemCount() > 0, 10000);
        QStringList out;
        for (int i = 0; i < tree->topLevelItemCount(); ++i)
            {
                QTreeWidgetItem *section = tree->topLevelItem(i);
                out << section->text(0) + QString(" (%1)").arg(section->childCount());
                if (i < 2)
                    for (int c = 0; c < qMin(4, section->childCount()); ++c)
                        out << "  " + section->child(c)->text(0) + " = " + section->child(c)->text(1);
            }
        w<QToolButton>("sysinfoCopyButton")->click();
        out << "copied starts: " + QApplication::clipboard()->text().section('\n', 0, 2).replace('\n', " | ");
        w<QToolButton>("sysinfoSaveJsonButton")->click();
        QString json;
        QDirIterator it(tmp.path() + "/home/androidprocmon/stats", {"device_*.json"}, QDir::Files, QDirIterator::Subdirectories);
        if (it.hasNext())
            {
                QFile f(it.next());
                QVERIFY(f.open(QIODevice::ReadOnly));
                const QJsonObject saved = QJsonDocument::fromJson(f.readAll()).object();
                json = QFileInfo(f).fileName().replace(QRegularExpression("\\d{4}-\\d\\d-\\d\\d_\\d\\d\\.\\d\\d\\.\\d\\d"), "<time>")
                       + " Device/Model=" + saved["Device"].toObject()["Model"].toString();
            }
        out << "json: " + json;
        out << "status: " + w<QLabel>("sysinfoStatusLabel")->text().replace(QRegularExpression("\\d\\d:\\d\\d:\\d\\d"), "<time>");
        tabs->setCurrentIndex(0);
        APM_COMPARE_GOLDEN("ui_sysinfo", out.join('\n') + '\n' + takeAdbCalls());
    }

    // the Files tab: partitions, app storage, disk I/O, a folder watched, a process's open files from the process list
    void filesTab()
    {
        takeAdbCalls();
        auto *mainTabs = container->findChild<QTabWidget *>("adbviewer_tabWidget");
        FilesView *files = container->adbViewer_cont->filesView;
        auto *tabs = w<QTabWidget>("filesTabs");
        host.show();
        const auto hide = qScopeGuard([this, mainTabs] { mainTabs->setCurrentIndex(0); host.hide(); });
        QVERIFY(QTest::qWaitForWindowExposed(&host));
        mainTabs->setCurrentWidget(files);
        QStringList out;
        // read when seen
        tabs->setCurrentIndex(1);
        QTRY_VERIFY_WITH_TIMEOUT(files->partitions_model->rowCount() > 0, 5000);
        out << QString("partitions: %1 (memory ones and the same storage twice hidden)").arg(files->partitions_model->rowCount());
        for (int r = 0; r < files->partitions_model->rowCount(); ++r)
            out << "  " + files->partitions_model->index(r, 0).data().toString() + " " + files->partitions_model->index(r, 2).data().toString() + " "
                       + files->partitions_model->index(r, 4).data().toString() + " " + files->partitions_model->index(r, 7).data().toString() + "%";
        w<QCheckBox>("partitionsAllCheck")->setChecked(true);
        QTRY_VERIFY_WITH_TIMEOUT(files->partitions_model->rowCount() > 9, 5000);
        out << QString("all: %1").arg(files->partitions_model->rowCount());
        w<QCheckBox>("partitionsAllCheck")->setChecked(false);
        tabs->setCurrentIndex(3);
        QTRY_VERIFY_WITH_TIMEOUT(files->apps_tableview->model()->rowCount() > 0, 5000);
        QAbstractItemModel *apps = files->apps_tableview->model();
        out << QString("apps: %1, data column hidden: %2").arg(apps->rowCount()).arg(files->apps_tableview->isColumnHidden(3));
        out << "biggest: " + apps->index(0, 0).data().toString() + " " + apps->index(0, 1).data().toString() + " " + apps->index(0, 5).data().toString();
        out << "summary starts: " + w<QLabel>("appsSummaryLabel")->text().section(QChar(0x2022), 0, 1);
        QStringList userApps;
        for (int r = 0; r < apps->rowCount(); ++r)
            if (apps->index(r, 1).data().toString() == "User")
                userApps << apps->index(r, 0).data().toString() + " [" + apps->index(r, 5).data().toString() + "]";
        userApps.sort();
        out << "user apps: " + userApps.join(", ");
        // an APK from this computer: its path as one argument, the list read again after it
        files->installApk("/home/me/apks/My App.apk");
        QTRY_COMPARE_WITH_TIMEOUT(w<QLabel>("appsStatusLabel")->text(), QString("Installed My App.apk"), 5000);
        QTRY_VERIFY_WITH_TIMEOUT(files->apps_tableview->model()->rowCount() > 0 && w<QPushButton>("appsRefreshButton")->isEnabled(), 5000);
        // disk I/O: the two recorded readings
        tabs->setCurrentIndex(2);
        w<QPushButton>("diskStartButton")->click();
        QTRY_VERIFY_WITH_TIMEOUT(files->diskIo->model()->rowCount() > 0 && !files->diskIo->model()->index(0, 2).data().toString().isEmpty(), 5000);
        w<QPushButton>("diskStartButton")->click();
        QTRY_COMPARE(w<QPushButton>("diskStartButton")->text(), QString("Start"));
        // the rates depend on the time between the readings (the fake gives both at once): the disks and that they have rates
        QAbstractItemModel *disks = files->diskIo->model();
        for (int r = 0; r < disks->rowCount(); ++r)
            out << "disk " + disks->index(r, 0).data().toString() + " rates: " + (disks->index(r, 1).data().isValid() ? "yes" : "no")
                       + ", read since boot " + disks->index(r, 6).data().toString();
        out << QString("disk charts: %1").arg(files->diskCharts()->listCharts.size());
        // a folder: the recorded events; reads and closes hidden until asked
        tabs->setCurrentIndex(0);
        w<QComboBox>("filesModeCombo")->setCurrentIndex(0);
        w<QComboBox>("filesTargetCombo")->setEditText("/sdcard/Download");
        w<QPushButton>("filesStartButton")->click();
        QAbstractItemModel *events = w<QTableView>("filesEventsTable")->model();
        QTRY_VERIFY_WITH_TIMEOUT(events->rowCount() >= 5, 5000);
        out << "folder: " + w<QLabel>("filesStatusLabel")->text();
        for (int r = 0; r < events->rowCount(); ++r)
            out << "  " + events->index(r, 1).data().toString() + " | " + events->index(r, 2).data().toString();
        w<QCheckBox>("filesNoiseCheck")->setChecked(true);
        out << QString("with reads and closes: %1").arg(events->rowCount());
        w<QCheckBox>("filesNoiseCheck")->setChecked(false);
        w<QLineEdit>("filesFilterEdit")->setText("2.txt");
        out << QString("filtered \"2.txt\": %1").arg(events->rowCount());
        w<QLineEdit>("filesFilterEdit")->clear();
        w<QToolButton>("filesSaveButton")->click();
        QDirIterator csv(tmp.path() + "/home/androidprocmon/stats", {"file_activity_*.csv"}, QDir::Files, QDirIterator::Subdirectories);
        QVERIFY(csv.hasNext());
        QFile saved(csv.next());
        QVERIFY(saved.open(QIODevice::ReadOnly));
        out << "csv: " + QString::fromUtf8(saved.readAll()).section('\n', 0, 1).replace(QRegularExpression("\\d{4}-\\d\\d-\\d\\d \\d\\d:\\d\\d:\\d\\d\\.\\d{3}"), "<dt>");
        w<QPushButton>("filesStartButton")->click();
        QTRY_VERIFY(!files->activity->isRunning());
        w<QToolButton>("filesClearButton")->click();
        // a process from the process list: "Open files..."
        mainTabs->setCurrentIndex(0);
        emit container->adbViewer_cont->processListView->openFilesRequested("com.android.systemui");
        QCOMPARE(mainTabs->currentWidget(), files);
        QTRY_VERIFY_WITH_TIMEOUT(events->rowCount() >= 2, 5000);
        out << "process: mode " + w<QComboBox>("filesModeCombo")->currentText() + ", " + w<QComboBox>("filesTargetCombo")->currentText();
        for (int r = 0; r < events->rowCount(); ++r)
            out << "  " + events->index(r, 1).data().toString() + " | " + events->index(r, 2).data().toString() + " | " + events->index(r, 3).data().toString();
        out << "open now: " + QString::number(files->openFiles_tableview->model()->rowCount());
        out << "status: " + w<QLabel>("filesStatusLabel")->text().replace(QRegularExpression("[0-9.]+ (B|kB|MiB)/s"), "<rate>");
        w<QPushButton>("filesStartButton")->click();
        QTRY_VERIFY(!files->activity->isRunning());
        APM_COMPARE_GOLDEN("ui_files", out.join('\n') + '\n' + takeAdbCalls());
    }

    // Browse: the device's folders (a folder of the test machine stands in, the browser's real commands run on it
    // in sh): folders first, links to folders open, new folder, rename, pull, push, delete, a folder that isn't there
    void fileBrowser()
    {
        const QString storage = tmp.path() + "/storage";
        QVERIFY(QDir().mkpath(storage + "/sdcard/Download"));
        const auto write = [](const QString &path, const QByteArray &bytes)
        {
            QFile file(path);
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write(bytes);
        };
        write(storage + "/sdcard/notes.txt", "remember");
        write(storage + "/sdcard/Download/a b.txt", "12345");
        QVERIFY(QFile::link("Download", storage + "/sdcard/Docs"));
        qputenv("FAKEADB_STORAGE", storage.toUtf8());
        const auto unset = qScopeGuard([] { qunsetenv("FAKEADB_STORAGE"); });

        auto *mainTabs = container->findChild<QTabWidget *>("adbviewer_tabWidget");
        FilesView *files = container->adbViewer_cont->filesView;
        FileBrowserView *browser = files->browser;
        host.show();
        const auto hide = qScopeGuard([this, mainTabs] { mainTabs->setCurrentIndex(0); host.hide(); });
        QVERIFY(QTest::qWaitForWindowExposed(&host));
        mainTabs->setCurrentWidget(files);
        QAbstractItemModel *shown = browser->files_tableview->model();
        const auto names = [shown] {
            QStringList list;
            for (int r = 0; r < shown->rowCount(); ++r)
                list << shown->index(r, 0).data().toString();
            return list.join(", ");
        };
        const auto choose = [browser, shown](const QString &name) {
            browser->files_tableview->clearSelection();
            for (int r = 0; r < shown->rowCount(); ++r)
                if (shown->index(r, 0).data().toString() == name)
                    browser->files_tableview->selectRow(r);
            return browser->selectedNames() == QStringList{name};
        };
        QLabel *status = w<QLabel>("browserStatusLabel");

        // read when seen, at shared storage
        files->tabs->setCurrentWidget(browser);
        QTRY_COMPARE_WITH_TIMEOUT(names(), QString("Docs, Download, notes.txt"), 5000);
        QCOMPARE(browser->currentPath(), QString("/sdcard"));
        QCOMPARE(status->text(), QString("3 item(s)"));
        QCOMPARE(shown->index(2, 1).data().toString(), QString("8 B"));
        QVERIFY(shown->index(0, 0).data(Qt::ToolTipRole).toString().endsWith("→ Download"));
        // a link to a folder opens; up again
        browser->files_tableview->setCurrentIndex(shown->index(0, 0));
        emit browser->files_tableview->activated(shown->index(0, 0));
        QTRY_COMPARE_WITH_TIMEOUT(names(), QString("a b.txt"), 5000);
        QCOMPARE(w<QLineEdit>("browserPathEdit")->text(), QString("/sdcard/Docs"));
        w<QToolButton>("browserUpButton")->click();
        QTRY_COMPARE_WITH_TIMEOUT(names(), QString("Docs, Download, notes.txt"), 5000);

        // new folder, renamed
        browser->makeFolder("it's new");
        QTRY_VERIFY_WITH_TIMEOUT(names().contains("it's new"), 5000);
        QCOMPARE(status->text(), QString("Made it's new"));
        QVERIFY(QFileInfo(storage + "/sdcard/it's new").isDir());
        browser->rename("it's new", "Docs");
        QCOMPARE(status->text(), QString("Docs is already there"));
        browser->rename("it's new", "renamed");
        QTRY_VERIFY_WITH_TIMEOUT(names().contains("renamed"), 5000);
        QVERIFY(QFileInfo(storage + "/sdcard/renamed").isDir());

        // pulled to the computer
        const QString pulled = tmp.path() + "/pulled";
        QVERIFY(QDir().mkpath(pulled));
        QVERIFY(choose("notes.txt"));
        QVERIFY(w<QPushButton>("browserPullButton")->isEnabled());
        browser->pullTo(pulled);
        QTRY_COMPARE_WITH_TIMEOUT(status->text(), QString("Pulled 1 item(s)"), 5000);
        QFile copy(pulled + "/notes.txt");
        QVERIFY(copy.open(QIODevice::ReadOnly));
        QCOMPARE(copy.readAll(), QByteArray("remember"));

        // pushed to the device, the folder read again
        const QString upload = tmp.path() + "/up load.txt";
        write(upload, "abc");
        browser->pushFiles({upload});
        QTRY_VERIFY_WITH_TIMEOUT(names().contains("up load.txt"), 5000);
        QCOMPARE(status->text(), QString("Pushed 1 file(s)"));
        QVERIFY(QFileInfo::exists(storage + "/sdcard/up load.txt"));

        // deleted after a yes; a no keeps it
        const auto answer = [](QMessageBox::StandardButton button) {
            QTimer::singleShot(300, [button]() {
                if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget()))
                    box->button(button)->click();
            });
        };
        answer(QMessageBox::No);
        browser->remove({"renamed"});
        QVERIFY(QFileInfo(storage + "/sdcard/renamed").isDir());
        answer(QMessageBox::Yes);
        browser->remove({"renamed", "up load.txt"});
        QTRY_VERIFY_WITH_TIMEOUT(!names().contains("renamed"), 5000);
        QCOMPARE(status->text(), QString("Deleted 2 item(s)"));
        QVERIFY(!QFileInfo::exists(storage + "/sdcard/renamed"));
        QVERIFY(!QFileInfo::exists(storage + "/sdcard/up load.txt"));

        // a folder that isn't there; an app's folder is read through run-as when it can be
        browser->open("/nope");
        QTRY_VERIFY_WITH_TIMEOUT(status->text().startsWith("Can't open /nope: "), 5000);
        QCOMPARE(shown->rowCount(), 0);
        QVERIFY(!w<QPushButton>("browserPushButton")->isEnabled());
        browser->open("/sdcard");
        QTRY_COMPARE_WITH_TIMEOUT(names(), QString("Docs, Download, notes.txt"), 5000);
        files->tabs->setCurrentIndex(0);
        takeAdbCalls();
    }

    // uninstalling asks with a box to tick (no accidental removal); a system app is removed for the phone's user
    // and can be restored
    void uninstallAsks()
    {
        FilesView *files = container->adbViewer_cont->filesView;
        QLabel *status = w<QLabel>("appsStatusLabel");
        QTRY_VERIFY_WITH_TIMEOUT(w<QPushButton>("appsRefreshButton")->isEnabled(), 5000);
        takeAdbCalls();
        // what the next dialog shows and does: tick or not, then the button
        QString shown;
        const auto answer = [&shown](bool tick, bool uninstall) {
            QTimer::singleShot(0, [&shown, tick, uninstall] {
                auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
                QVERIFY(dialog && dialog->objectName() == "uninstallDialog");
                auto *sure = dialog->findChild<QCheckBox *>("uninstallConfirmCheck");
                auto *remove = dialog->findChild<QPushButton *>("uninstallButton");
                shown = dialog->findChild<QLabel *>()->text();
                shown += QString(" | button %1, default cancel %2").arg(remove->isEnabled())
                             .arg(dialog->findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Cancel)->isDefault());
                if (tick)
                    sure->setChecked(true);
                if (uninstall)
                    {
                        // Enter does not do it: Cancel is the default
                        QTest::keyClick(dialog, Qt::Key_Return);
                        QVERIFY(!dialog->isVisible());
                        return;
                    }
                remove->click();
            });
        };
        // not ticked: Enter is Cancel, nothing is removed
        answer(false, true);
        files->uninstallApp("com.example.app1");
        QVERIFY(shown.startsWith("<b>com.example.app1</b> is uninstalled from 0123456789abcdef"));
        QVERIFY(shown.endsWith("| button 0, default cancel 1"));
        // ticked: the user's app goes
        answer(true, false);
        files->uninstallApp("com.example.app1");
        QTRY_COMPARE_WITH_TIMEOUT(status->text(), QString("Uninstalled com.example.app1"), 5000);
        // gone from the list, though diskstats names it until Android counts the sizes again
        QTRY_VERIFY_WITH_TIMEOUT(w<QPushButton>("appsRefreshButton")->isEnabled(), 5000);
        QVERIFY(files->apps_model->findItems("com.example.app2").size() == 1);
        QVERIFY(files->apps_model->findItems("com.example.app1").isEmpty());
        // a part of the system: for the phone's user, said what it means
        answer(true, false);
        files->uninstallApp("com.android.systemui");
        QVERIFY(shown.contains("is a part of the system of 0123456789abcdef"));
        QVERIFY(shown.contains("Restore system app..."));
        QTRY_VERIFY_WITH_TIMEOUT(status->text().startsWith("Uninstalled com.android.systemui for the phone's user"), 5000);
        // back: the removed ones to choose from
        QStringList offered;
        QTimer::singleShot(200, [&offered] {
            auto *dialog = qobject_cast<QInputDialog *>(QApplication::activeModalWidget());
            QVERIFY(dialog);
            offered = dialog->comboBoxItems();
            dialog->setTextValue("com.example.bloat");
            dialog->accept();
        });
        w<QPushButton>("appsRestoreButton")->click();
        QTRY_COMPARE_WITH_TIMEOUT(status->text(), QString("Restored com.example.bloat"), 5000);
        QCOMPARE(offered, QStringList{"com.example.bloat"});
        QTRY_VERIFY_WITH_TIMEOUT(w<QPushButton>("appsRefreshButton")->isEnabled(), 5000);
        const QString calls = takeAdbCalls();
        QVERIFY(calls.contains("shell pm uninstall 'com.example.app1'\n"));
        QCOMPARE(calls.count("pm uninstall 'com.example.app1'"), 1);
        QVERIFY(calls.contains("shell pm uninstall --user 0 'com.android.systemui'\n"));
        QVERIFY(calls.contains("shell cmd package install-existing 'com.example.bloat'\n"));
        // the next tests see the apps as before: the fake device forgets the uninstalls, the list is read again
        QFile::remove(logPath() + ".removed");
        w<QPushButton>("appsRefreshButton")->click();
        QTRY_VERIFY_WITH_TIMEOUT(w<QPushButton>("appsRefreshButton")->isEnabled() && !files->apps_model->findItems("com.example.app1").isEmpty(), 5000);
        takeAdbCalls();
    }

    void topMonitor()
    {
        w<QLineEdit>("topFilterEdit")->setText("com.android.systemui");
        w<QSpinBox>("topIntervalSpin")->setValue(2);
        auto *model = w<QTableView>("topTable")->model();
        QTest::mouseClick(w<QPushButton>("topStartStopButton"), Qt::LeftButton);
        QTRY_VERIFY_WITH_TIMEOUT(model->rowCount() >= 3, 15000);
        QTest::mouseClick(w<QPushButton>("topStartStopButton"), Qt::LeftButton);
        QTRY_COMPARE_WITH_TIMEOUT(w<QPushButton>("topStartStopButton")->text(), QString("Start"), 5000);
        QString out = "button: " + w<QPushButton>("topStartStopButton")->text() + '\n';
        out += dumpTable("topTable", 3);
        out += csvFile("_top.csv");
        out += dumpCharts("topCharts");
        APM_COMPARE_GOLDEN("ui_top", out + takeAdbCalls());
    }

    void dumpsysMonitor()
    {
        w<QLineEdit>("dumpsysFilterEdit")->setText("com.android.systemui");
        auto *model = w<QTableView>("dumpsysTable")->model();
        QTest::mouseClick(w<QPushButton>("dumpsysStartStopButton"), Qt::LeftButton);
        QTRY_VERIFY_WITH_TIMEOUT(model->rowCount() >= 1, 10000);
        QTest::mouseClick(w<QPushButton>("dumpsysStartStopButton"), Qt::LeftButton);
        QString out = "interval: " + QString::number(w<QSpinBox>("dumpsysIntervalSpin")->value())
                      + " button: " + w<QPushButton>("dumpsysStartStopButton")->text() + '\n';
        out += dumpTable("dumpsysTable", 1);
        out += csvFile("_dumpsys.csv");
        out += dumpCharts("dumpsysCharts");
        APM_COMPARE_GOLDEN("ui_dumpsys", out + takeAdbCalls());
    }

    void logcat()
    {
        QComboBox *filter = w<QComboBox>("logcatFilterCombo");
        filter->setCurrentText("(.+libEGL.+\\))");
        w<QCheckBox>("logcatRegexpCheck")->setChecked(true);
        w<QCheckBox>("logcatFilterEnableCheck")->setChecked(true);
        // click(): the section is laid out only once shown (a mouse click at the middle of a 640x480 box misses it)
        w<QCheckBox>("logcatEnableCheck")->click();
        QPlainTextEdit *all = w<QPlainTextEdit>("logcatAllText");
        QTRY_VERIFY_WITH_TIMEOUT(all->toPlainText().contains("FATAL EXCEPTION"), 10000);
        w<QCheckBox>("logcatEnableCheck")->click();
        QTRY_VERIFY_WITH_TIMEOUT(all->toPlainText().contains("Adb closed"), 5000);
        QString out = "all:\n" + all->toPlainText() + "\nfiltered:\n" + w<QPlainTextEdit>("logcatFilteredText")->toPlainText() + '\n';
        APM_COMPARE_GOLDEN("ui_logcat", out + takeAdbCalls());
    }

    // the log follows its end while the view is at the bottom, from the first lines on;
    // scrolled up it stays where the user looks, and follows again once back at the bottom
    void logcatFollowsTheEnd()
    {
        qputenv("FAKEADB_LOGCAT_CHUNKS", "1000");
        QPlainTextEdit *all = w<QPlainTextEdit>("logcatAllText");
        QScrollBar *bar = all->verticalScrollBar();
        all->clear();
        w<QCheckBox>("logcatEnableCheck")->click();
        const auto lines = [all] { return all->blockCount(); };
        QTRY_VERIFY_WITH_TIMEOUT(lines() > 500, 10000);
        QTRY_VERIFY(bar->maximum() > 0);

        QCOMPARE(bar->value(), bar->maximum());
        // scrolled up by the user
        bar->triggerAction(QAbstractSlider::SliderToMinimum);
        const int before = lines();
        QTRY_VERIFY_WITH_TIMEOUT(lines() > before + 300, 10000);
        QCOMPARE(bar->value(), 0);
        // back at the bottom
        bar->triggerAction(QAbstractSlider::SliderToMaximum);
        const int again = lines();
        QTRY_VERIFY_WITH_TIMEOUT(lines() > again + 300, 10000);
        QCOMPARE(bar->value(), bar->maximum());
        w<QCheckBox>("logcatEnableCheck")->click();
        QTRY_VERIFY_WITH_TIMEOUT(all->toPlainText().contains("Adb closed"), 5000);
        qunsetenv("FAKEADB_LOGCAT_CHUNKS");
        all->clear();
        takeAdbCalls();
    }

    void console()
    {
        QLineEdit *input = w<QLineEdit>("consoleInput");
        QPlainTextEdit *output = w<QPlainTextEdit>("consoleOutput");
        // the first command after the shell starts is not lost (it was)
        input->setText("echo one");
        QTest::mouseClick(w<QPushButton>("consoleExecuteButton"), Qt::LeftButton);
        input->setText("echo two");
        QTest::mouseClick(w<QPushButton>("consoleExecuteButton"), Qt::LeftButton);
        QTRY_VERIFY_WITH_TIMEOUT(output->toPlainText().contains("\ntwo"), 5000);
        APM_COMPARE_GOLDEN("ui_console", "output:\n" + output->toPlainText() + '\n' + takeAdbCalls());
    }

    // an app asked for before it runs: followed when it starts, crashes and starts again with another
    // pid; what it wrote before the crash stays, the crash stands out and is said in a toast
    void logcatFollowsAnApp()
    {
        qputenv("FAKEADB_LOGCAT", "synthetic/logcat_restart.txt");
        qputenv("FAKEADB_PIDOF", "");
        QPlainTextEdit *all = w<QPlainTextEdit>("logcatAllText");
        QLineEdit *app = w<QLineEdit>("logcatAppEdit");
        // the lines of the tests before gone
        w<QToolButton>("logcatClearViewButton")->click();
        const auto messages = [all] {
            QStringList shown;
            for (const QString &line : all->toPlainText().split('\n', Qt::SkipEmptyParts))
                {
                    const Logcat::Entry e = Logcat::parse(line);
                    if (e.valid)
                        shown << QString::number(e.pid) + " " + e.message.trimmed().left(30);
                }
            return shown;
        };
        const auto toasts = [] {
            QStringList texts;
            for (QWidget *top : QApplication::topLevelWidgets())
                if (auto *label = qobject_cast<QLabel *>(top); label && label->isVisible() && (label->windowFlags() & Qt::ToolTip))
                    texts << label->text();
            return texts.join('|');
        };
        app->setText("com.example.app");
        QMetaObject::invokeMethod(app, "returnPressed");
        QTRY_VERIFY(app->toolTip().contains("not running"));
        w<QCheckBox>("logcatEnableCheck")->click();
        QTRY_VERIFY_WITH_TIMEOUT(all->toPlainText().contains("second run"), 10000);
        QCOMPARE(messages(), (QStringList{
                     "4076 Start proc 4321:com.example.ap",
                     "4321 first run",
                     "4321 FATAL EXCEPTION: main",
                     "4321 Process: com.example.app, PID:",
                     "4321 java.lang.IllegalStateExceptio",
                     "4321 at com.example.app.Main.onCrea",
                     "4076 Process com.example.app (pid 4",
                     "4076 Start proc 4500:com.example.ap",
                     "4500 second run",
                     "4076 ANR in com.example.app (com.ex"}));
        QCOMPARE(app->toolTip(), QString("com.example.app: PID 4500; followed when it starts again"));
        QTRY_VERIFY(toasts().contains("com.example.app crashed (PID 4321)"));
        QTRY_VERIFY(toasts().contains("com.example.app is not responding"));
        // the crash on a red ground, the rest not
        QStringList red;
        for (QTextBlock block = all->document()->begin(); block.isValid(); block = block.next())
            for (const QTextLayout::FormatRange &range : block.layout()->formats())
                if (range.format.hasProperty(QTextFormat::BackgroundBrush) && range.start == 0)
                    red << Logcat::parse(block.text()).message.left(16);
        QCOMPARE(red, (QStringList{"FATAL EXCEPTION:", "Process: com.exa", "java.lang.Illega", "\tat com.example.", "ANR in com.examp"}));
        // the device's pidof: the earlier pid is kept, the view not drawn again
        qputenv("FAKEADB_PIDOF", "4500");
        const int blocks = all->blockCount();
        QMetaObject::invokeMethod(app, "returnPressed");
        QTest::qWait(500);
        QCOMPARE(all->blockCount(), blocks);
        QVERIFY(all->toPlainText().contains("first run"));
        // another app: only its own
        app->setText("com.example.application");
        QMetaObject::invokeMethod(app, "returnPressed");
        QTRY_VERIFY(!all->toPlainText().contains("first run"));
        QTRY_VERIFY(app->toolTip().contains("com.example.application is not running"));
        QCOMPARE(messages(), QStringList{"4510 Start proc 4510:com.example.ap"});
        app->clear();
        QTRY_VERIFY(all->toPlainText().contains("not the app"));
        w<QCheckBox>("logcatEnableCheck")->click();
        QTRY_VERIFY_WITH_TIMEOUT(all->toPlainText().contains("Adb closed"), 5000);
        qunsetenv("FAKEADB_LOGCAT");
        qunsetenv("FAKEADB_PIDOF");
        all->clear();
        takeAdbCalls();
    }

    // the two monitor intervals follow each other
    void intervalsLinked()
    {
        w<QSpinBox>("topIntervalSpin")->setValue(7);
        const int dumpsys = w<QSpinBox>("dumpsysIntervalSpin")->value();
        w<QSpinBox>("dumpsysIntervalSpin")->setValue(3);
        const int top = w<QSpinBox>("topIntervalSpin")->value();
        w<QSpinBox>("topIntervalSpin")->setValue(2);
        APM_COMPARE_GOLDEN("ui_intervals", QString("top 7 -> dumpsys %1\ndumpsys 3 -> top %2\n").arg(dumpsys).arg(top));
    }

    // "Refresh devices" toggles the monitors: stopped ones with a filter start (known quirk)
    // a device that cannot be used is listed, with what to do; nothing is asked of it
    void unauthorizedDevice()
    {
        QFile list(devicesPath());
        QVERIFY(list.open(QIODevice::WriteOnly));
        list.write("List of devices attached\nR58M12ABCDE            unauthorized usb:1-2 transport_id:4\n\n");
        list.close();
        takeAdbCalls();
        refreshDevices();
        QStringList out;
        out << "device: " + w<QComboBox>("deviceCombo")->currentText();
        out << "status visible: " + QString::number(w<QLabel>("deviceStatusLabel")->isVisibleTo(container));
        out << "status: " + QTextDocumentFragment::fromHtml(w<QLabel>("deviceStatusLabel")->text()).toPlainText().remove(QChar(0xFFFC)).trimmed();
        out << "version label: " + w<QLabel>("androidVersionLabel")->text();
        // no device at all
        QVERIFY(list.open(QIODevice::WriteOnly));
        list.write("List of devices attached\n\n");
        list.close();
        refreshDevices();
        out << "no device: " + QTextDocumentFragment::fromHtml(w<QLabel>("deviceStatusLabel")->text()).toPlainText().remove(QChar(0xFFFC)).trimmed();
        // back: the phone, and the line goes away
        list.remove();
        refreshDevices();
        out << "back: " + w<QComboBox>("deviceCombo")->currentText() + " status visible: "
               + QString::number(w<QLabel>("deviceStatusLabel")->isVisibleTo(container));
        APM_COMPARE_GOLDEN("ui_unauthorized", out.join('\n') + '\n' + takeAdbCalls());
    }

    // "authorizing" (adb says it while the phone shows "Allow USB debugging?"): listed like an
    // unauthorized device, with the same icon and the same hint
    void authorizingDevice()
    {
        QFile list(devicesPath());
        const auto restore = qScopeGuard([this, &list] { list.remove(); refreshDevices(); });
        const auto shown = [&](const QString &state)
        {
            QVERIFY(list.open(QIODevice::WriteOnly));
            list.write(("List of devices attached\nR58M12ABCDE            " + state + " usb:1-2 transport_id:4\n\n").toUtf8());
            list.close();
            refreshDevices();
        };
        const auto icon = [this] { return w<QComboBox>("deviceCombo")->itemIcon(0).pixmap(QSize(16, 16)).toImage(); };
        const auto status = [this]
        { return QTextDocumentFragment::fromHtml(w<QLabel>("deviceStatusLabel")->text()).toPlainText().remove(QChar(0xFFFC)).trimmed(); };
        shown("unauthorized");
        const QImage unauthorizedIcon = icon();
        const QString unauthorizedStatus = status();
        shown("authorizing");
        QCOMPARE(w<QComboBox>("deviceCombo")->currentText(), QString("R58M12ABCDE"));
        QCOMPARE(status(), unauthorizedStatus);
        QVERIFY(icon() == unauthorizedIcon);
        takeAdbCalls();
    }

    // unplugged while the top monitor runs: it stops, says it waits, and runs again when the phone is back
    void hotPlug()
    {
        // the filter the tests after this one go on with
        const QString filter = w<QLineEdit>("topFilterEdit")->text();
        w<QLineEdit>("topFilterEdit")->setText("com.android.systemui");
        auto *top = w<QTableView>("topTable")->model();
        QTest::mouseClick(w<QPushButton>("topStartStopButton"), Qt::LeftButton);
        QTRY_VERIFY_WITH_TIMEOUT(top->rowCount() >= 1, 15000);
        takeAdbCalls();
        QStringList out;
        QFile list(devicesPath());
        QVERIFY(list.open(QIODevice::WriteOnly));
        list.write("List of devices attached\n\n");
        list.close();
        // no Refresh: the watcher sees it
        QTRY_COMPARE_WITH_TIMEOUT(w<QComboBox>("deviceCombo")->count(), 0, 5000);
        out << "unplugged: top " + w<QPushButton>("topStartStopButton")->text();
        out << "status: " + QTextDocumentFragment::fromHtml(w<QLabel>("deviceStatusLabel")->text()).toPlainText().remove(QChar(0xFFFC)).trimmed();
        list.remove();
        QTRY_COMPARE_WITH_TIMEOUT(w<QComboBox>("deviceCombo")->count(), 1, 5000);
        QTRY_COMPARE_WITH_TIMEOUT(w<QPushButton>("topStartStopButton")->text(), QString("Stop"), 5000);
        out << "back: " + w<QComboBox>("deviceCombo")->currentText() + ", top " + w<QPushButton>("topStartStopButton")->text()
               + ", status visible " + QString::number(w<QLabel>("deviceStatusLabel")->isVisibleTo(container));
        // the monitor's top started again (in the log once the fake adb is up)
        QStringList calls;
        const auto collect = [&] {
            for (const QString &line : takeAdbCalls().split('\n', Qt::SkipEmptyParts).mid(1))
                if (!calls.contains(line))
                    calls << line;
            return calls.join('\n');
        };
        // and a row of it in (with its thread count asked)
        const int rowsBack = top->rowCount();
        QTRY_VERIFY_WITH_TIMEOUT(top->rowCount() > rowsBack, 15000);
        QTRY_VERIFY_WITH_TIMEOUT(collect().contains("--line-buffered"), 5000);
        QTest::mouseClick(w<QPushButton>("topStartStopButton"), Qt::LeftButton);
        QTRY_COMPARE_WITH_TIMEOUT(w<QPushButton>("topStartStopButton")->text(), QString("Start"), 5000);
        w<QLineEdit>("topFilterEdit")->setText(filter);
        // the monitor starting again and the device asked again run side by side: sorted, not in order
        collect();
        calls.sort();
        APM_COMPARE_GOLDEN("ui_hotplug", out.join('\n') + "\nadb calls (sorted):\n" + calls.join('\n') + '\n');
    }

    // Wi-Fi: pairing (wrong code, right code, the address found by mDNS), switching from USB, disconnecting
    void wifi()
    {
        auto *viewer = container->findChild<adbViewer *>();
        WifiDialog dialog(viewer);
        dialog.show();
        auto *log = dialog.findChild<QPlainTextEdit *>("wifiLog");
        auto *pairButton = dialog.findChild<QPushButton *>("wifiPairButton");
        auto *combo = w<QComboBox>("deviceCombo");
        const auto idle = [&] { return pairButton->isEnabled(); };
        takeAdbCalls();
        // nonsense is not sent
        dialog.findChild<QLineEdit *>("wifiPairAddressEdit")->setText("192.168.1.20");
        dialog.findChild<QLineEdit *>("wifiPairCodeEdit")->setText("123456");
        QTest::mouseClick(pairButton, Qt::LeftButton);
        dialog.findChild<QLineEdit *>("wifiPairAddressEdit")->setText("192.168.1.20:37099");
        dialog.findChild<QLineEdit *>("wifiPairCodeEdit")->setText("000000");
        QTest::mouseClick(pairButton, Qt::LeftButton);
        QTRY_VERIFY(log->toPlainText().contains("Pairing failed"));
        QTRY_VERIFY(idle());
        dialog.findChild<QLineEdit *>("wifiPairCodeEdit")->setText("123456");
        QTest::mouseClick(pairButton, Qt::LeftButton);
        // paired, connected by itself to the address mDNS told, chosen in the list once it is there
        QTRY_VERIFY_WITH_TIMEOUT(combo->currentText() == "192.168.1.20:41027", 5000);
        QTRY_VERIFY(idle());
        // its version and top asked before another device is chosen (else they are dropped, as they should)
        settle();
        QCOMPARE(dialog.findChild<QLineEdit *>("wifiConnectAddressEdit")->text(), QString("192.168.1.20:41027"));
        QCOMPARE(dialog.findChild<QComboBox *>("wifiNetworkDevicesCombo")->count(), 1);
        // the USB way needs the USB phone chosen
        QVERIFY(!dialog.findChild<QPushButton *>("wifiSwitchButton")->isEnabled());
        combo->setCurrentIndex(combo->findText("0123456789abcdef"));
        settle();
        QTRY_VERIFY(dialog.findChild<QPushButton *>("wifiSwitchButton")->isEnabled());
        QTest::mouseClick(dialog.findChild<QPushButton *>("wifiSwitchButton"), Qt::LeftButton);
        QTRY_VERIFY_WITH_TIMEOUT(combo->currentText() == "192.168.1.20:5555", 8000);
        QTRY_VERIFY(idle());
        settle();
        // disconnect both
        auto *network = dialog.findChild<QComboBox *>("wifiNetworkDevicesCombo");
        QTRY_COMPARE(network->count(), 2);
        while (network->count() > 0)
            {
                const int before = network->count();
                QTest::mouseClick(dialog.findChild<QPushButton *>("wifiDisconnectButton"), Qt::LeftButton);
                QTRY_COMPARE_WITH_TIMEOUT(network->count(), before - 1, 5000);
                QTRY_VERIFY(idle());
            }
        QTRY_COMPARE(combo->currentText(), QString("0123456789abcdef"));
        dialog.close();
        QFile::remove(devicesPath());
        APM_COMPARE_GOLDEN("ui_wifi", log->toPlainText() + "\n" + takeAdbCalls());
    }

    // a chart: data's own time, gaps for "not found", nothing below zero, a cap, the values under the cursor,
    // click freezes / drag moves / double-click fits
    void chartBehaviour()
    {
        QMainWindow host;
        chartRealTime chart(&host);
        chart.addGraphs({"A", "[B]"});
        host.resize(600, 400);
        host.show();
        QVERIFY(QTest::qWaitForWindowExposed(&host));
        const QDateTime start = QDateTime::fromString("2026-11-29T10:00:00.000", Qt::ISODateWithMs);
        chart.dataSlot(start, {5, -1});
        chart.dataSlot(start.addSecs(2), {50, 7});
        QCPGraph *a = chart.customPlot->graph(0);
        QCPGraph *b = chart.customPlot->graph(1);
        QCOMPARE(a->data()->size(), 2);
        QCOMPARE(a->data()->constBegin()->key, start.toMSecsSinceEpoch() / 1000.0);
        QVERIFY(std::isnan(b->data()->constBegin()->value));
        QCOMPARE(chart.customPlot->yAxis->range().lower, 0.0);
        QVERIFY(chart.customPlot->yAxis->range().upper >= 55);
        // the time in the parsed form of both of the monitors' formats
        QCOMPARE(chartManager::parseTime("2026-11-29 10:00:00.000"), start);
        QCOMPARE(chartManager::parseTime("2026-11-29T10:00:00.000"), start);
        QCOMPARE(chartManager::parseTime("29/11/2026_10:00:00"), start);
        QVERIFY(!chartManager::parseTime("yesterday").isValid());

        // the values at the nearest point, on this chart as another one asks
        chart.showTracerAtTime(start.addMSecs(600).toMSecsSinceEpoch());
        QCOMPARE(chart.tooltipText(), QString("2026-11-29 10:00:00.000\nA: 5\n[B]: ---"));
        chart.showTracerAtTime(start.addMSecs(1500).toMSecsSinceEpoch());
        QCOMPARE(chart.tooltipText(), QString("2026-11-29 10:00:02.000\nA: 50\n[B]: 7"));
        chart.hideTooltipAndTracers();
        QVERIFY(chart.tooltipText().isEmpty());

        // a click freezes, another lets go; a drag moves the view and stops following; a double-click fits
        chart.setMoveZoom(true);
        QWidget *plot = chart.customPlot;
        const QPoint middle(plot->width() / 2, plot->height() / 2);
        QTest::mouseClick(plot, Qt::LeftButton, Qt::NoModifier, middle);
        QVERIFY(chart.isFrozen());
        QTest::qWait(QApplication::doubleClickInterval() + 50);
        QTest::mouseClick(plot, Qt::LeftButton, Qt::NoModifier, middle);
        QVERIFY(!chart.isFrozen());
        QVERIFY(chart.isFollowing());
        QTest::qWait(QApplication::doubleClickInterval() + 50);
        QTest::mousePress(plot, Qt::LeftButton, Qt::NoModifier, middle);
        QTest::mouseMove(plot, middle + QPoint(80, 0));
        QTest::mouseRelease(plot, Qt::LeftButton, Qt::NoModifier, middle + QPoint(80, 0));
        QVERIFY(!chart.isFollowing());
        QVERIFY(!chart.isFrozen());
        const QCPRange moved = chart.customPlot->xAxis->range();
        chart.dataSlot(start.addSecs(4), {20, 8});
        QCOMPARE(chart.customPlot->xAxis->range(), moved);   // not followed
        QTest::qWait(QApplication::doubleClickInterval() + 50);
        QTest::mouseDClick(plot, Qt::LeftButton, Qt::NoModifier, middle);
        QVERIFY(chart.isFollowing());
        QCOMPARE(chart.customPlot->xAxis->range().upper, start.addSecs(4).toMSecsSinceEpoch() / 1000.0);

        // at most maxPoints a graph: the oldest go
        for (int i = 0; i < chartRealTime::maxPoints + 5; ++i)
            chart.dataSlot(start.addSecs(10 + i), {double(i), 1});
        QCOMPARE(a->data()->size(), chartRealTime::maxPoints);
        QCOMPARE(a->data()->constBegin()->value, 5.0);

        // reset empties every graph, not only the last one
        chart.reset();
        QCOMPARE(a->data()->size(), 0);
        QCOMPARE(b->data()->size(), 0);
    }

    // the charts sit in their scroll area, none a window of its own; without "Move/zoom" a drag
    // does not move a chart and the wheel scrolls the page; an undocked chart leaves a note in its place
    // rules set again: the charts of the new rules replace the old ones (they used to be added to them)
    void chartRulesSetTwice()
    {
        QWidget holder;
        auto *charts = new chartManager(&holder);
        charts->setjsonChartRuleObject(R"({"charts":[{"chart":"Mem","graphs":[{"name":"A","rule":"A"}]},{"chart":"Cpu","graphs":[{"name":"B","rule":"B"}]}]})");
        QCOMPARE(charts->listCharts.size(), 2);
        charts->setjsonChartRuleObject(R"({"charts":[{"chart":"One","graphs":[{"name":"B","rule":"B"}]},{"chart":"Two","graphs":[{"name":"A","rule":"A"}]},)"
                                       R"({"chart":"Three","graphs":[{"name":"C","rule":"C"}]}]})");
        QStringList titles;
        for (chartRealTime *chart : std::as_const(charts->listCharts))
            titles << chart->chartTitle();
        QCOMPARE(titles, QStringList({"One", "Two", "Three"}));
        QCOMPARE(charts->chartRules, QList<QStringList>({{"B"}, {"A"}, {"C"}}));
        QCOMPARE(charts->main_gridlayout->count(), 3);
        QCOMPARE(holder.findChildren<chartRealTime *>().size(), 3);
        // the new charts in the grid's first rows: two in a row (the chart is a window: isAncestorOf stops at it)
        QObject *place = charts->listCharts[2];
        while (place && place->parent() != &holder)
            place = place->parent();
        QCOMPARE(charts->main_gridlayout->itemAtPosition(1, 0)->widget(), place);
    }

    void chartWheelAndPopOut()
    {
        QScrollArea area;
        area.setWidgetResizable(true);
        auto *holder = new QWidget();
        chartManager charts(holder);
        charts.setjsonChartRuleObject(R"({"charts":[{"chart":"Mem","graphs":[{"name":"A","rule":"A"}]},{"chart":"Cpu","graphs":[{"name":"B","rule":"B"}]}]})");
        area.setWidget(holder);
        area.resize(600, 400);
        area.show();
        QVERIFY(QTest::qWaitForWindowExposed(&area));
        for (chartRealTime *each : std::as_const(charts.listCharts))
            {
                QWidget *chartWindow = each->chart_dockwidget->parentWidget();
                QVERIFY(!chartWindow->isWindow());
                QVERIFY(chartWindow->isVisible());
                QVERIFY(holder->isAncestorOf(each->customPlot));
                QCOMPARE(each->customPlot->window(), static_cast<QWidget *>(&area));
            }
        for (const char *name : {"topCharts", "dumpsysCharts"})
            for (chartRealTime *each : std::as_const(w<chartManager>(name)->listCharts))
                QVERIFY(!each->chart_dockwidget->parentWidget()->isWindow());

        chartRealTime *chart = charts.listCharts.first();
        QCustomPlot *plot = chart->customPlot;
        const QPointF middle(plot->width() / 2, plot->height() / 2);
        auto wheel = [&](Qt::KeyboardModifiers modifiers)
        {
            QWheelEvent event(middle, plot->mapToGlobal(middle), QPoint(), QPoint(0, 120), Qt::NoButton, modifiers, Qt::NoScrollPhase, false);
            QApplication::sendEvent(plot, &event);
            return event.isAccepted();
        };
        const QCPRange start = plot->xAxis->range();
        QVERIFY(!wheel(Qt::NoModifier));   // ignored: the scroll area under it takes it
        QVERIFY(!wheel(Qt::ControlModifier));
        QCOMPARE(plot->xAxis->range(), start);
        const QPoint from = middle.toPoint();
        QTest::mousePress(plot, Qt::LeftButton, Qt::NoModifier, from);
        QTest::mouseMove(plot, from + QPoint(80, 0));
        QTest::mouseRelease(plot, Qt::LeftButton, Qt::NoModifier, from + QPoint(80, 0));
        QCOMPARE(plot->xAxis->range(), start);
        QVERIFY(chart->isFollowing());
        // on: the wheel zooms, a drag moves
        charts.setMoveZoom(true);
        QVERIFY(wheel(Qt::NoModifier));
        QVERIFY(plot->xAxis->range() != start);
        QVERIFY(!chart->isFollowing());
        chart->fitView();
        const QCPRange fitted = plot->xAxis->range();
        QTest::qWait(QApplication::doubleClickInterval() + 50);
        QTest::mousePress(plot, Qt::LeftButton, Qt::NoModifier, from);
        QTest::mouseMove(plot, from + QPoint(80, 0));
        QTest::mouseRelease(plot, Qt::LeftButton, Qt::NoModifier, from + QPoint(80, 0));
        QVERIFY(plot->xAxis->range() != fitted);
        chart->fitView();
        charts.setMoveZoom(false);

        auto *place = qobject_cast<QStackedWidget *>(charts.main_gridlayout->itemAt(0)->widget());
        QVERIFY(place);
        QCOMPARE(place->currentIndex(), 0);
        chart->chart_dockwidget->setFloating(true);
        QCOMPARE(place->currentIndex(), 1);
        QVERIFY(place->currentWidget()->isVisible());
        QVERIFY(place->currentWidget()->findChild<QLabel *>()->text().contains("Mem"));
        // the other chart stays in its place
        QVERIFY(charts.listCharts.last()->chart_dockwidget->parentWidget()->isVisible());
        place->currentWidget()->findChild<QPushButton *>()->click();
        QVERIFY(!chart->chart_dockwidget->isFloating());
        QCOMPARE(place->currentIndex(), 0);
        QVERIFY(!chart->chart_dockwidget->parentWidget()->isWindow());
    }

    // saving says so in a toast, no window to click away; the data folder is the one set in Settings
    void savedToasts()
    {
        const auto toasts = [] {
            QStringList texts;
            for (QWidget *top : QApplication::topLevelWidgets())
                if (auto *label = qobject_cast<QLabel *>(top); label && label->isVisible() && (label->windowFlags() & Qt::ToolTip))
                    texts << label->text();
            return texts;
        };
        // an empty data folder of its own: nothing to open yet (a real file manager would start otherwise)
        const QString dataFolder = tmp.path() + "/data";
        QSettings().setValue("statsDir", dataFolder);
        QTest::mouseClick(w<QToolButton>("openDataFolderButton"), Qt::LeftButton);
        QTRY_VERIFY(toasts().join('|').contains("Nothing is saved there yet"));
        QTest::mouseClick(w<QToolButton>("topOpenFolderButton"), Qt::LeftButton);
        QTRY_VERIFY(toasts().join('|').contains("Nothing is saved there yet"));

        // the charts saved into this run's folder in it
        auto *save = container->savechartimages_toolbutton;
        QTest::mouseClick(save, Qt::LeftButton);
        QTRY_VERIFY(toasts().join('|').contains("Saved "));
        QDirIterator images(dataFolder, {"*.png"}, QDir::Files, QDirIterator::Subdirectories);
        int count = 0;
        while (images.hasNext())
            {
                images.next();
                count++;
            }
        QVERIFY(count >= 2);
        QVERIFY(toasts().join('|').contains(QString::number(count) + " charts"));

        // Settings: saved without a message box
        SettingsWindow settings(&host);
        settings.accept();
        QTRY_VERIFY(toasts().join('|').contains("Settings saved"));
        QSettings().remove("statsDir");
    }

    // the device's screen: a screenshot into the data folder and the clipboard, a recording that counts its
    // time, is stopped with Ctrl+C, copied and removed from the device; the device's complaint is said
    void screenCapture()
    {
        ScreenCaptureView *screen = container->adbViewer_cont->screenCaptureView;
        const auto toasts = [] {
            QStringList texts;
            for (QWidget *top : QApplication::topLevelWidgets())
                if (auto *label = qobject_cast<QLabel *>(top); label && label->isVisible() && (label->windowFlags() & Qt::ToolTip))
                    texts << label->text();
            return texts.join('|');
        };
        const QString dataFolder = tmp.path() + "/screens";
        QSettings().setValue("statsDir", dataFolder);
        takeAdbCalls();
        QVERIFY(screen->screenshot_toolbutton->isEnabled());
        QCOMPARE(screen->record_toolbutton->text(), QString("Record"));
        screen->screenshot_toolbutton->click();
        QTRY_VERIFY(screen->lastSaved().endsWith(".png"));
        QVERIFY(screen->lastSaved().startsWith(dataFolder + "/"));
        QVERIFY(QFileInfo(screen->lastSaved()).fileName().startsWith("screenshot_"));
        QCOMPARE(QImage(screen->lastSaved()).size(), QSize(36, 64));
        QCOMPARE(QApplication::clipboard()->image().size(), QSize(36, 64));
        QTRY_VERIFY(toasts().contains("(copied to the clipboard)"));
        // a device that gives no picture
        qputenv("FAKEADB_SCREENCAP", "broken");
        const QString shot = screen->lastSaved();
        screen->screenshot_toolbutton->click();
        QTRY_VERIFY(toasts().contains("Nothing saved: Error: Unable to get the display"));
        qunsetenv("FAKEADB_SCREENCAP");
        QCOMPARE(screen->lastSaved(), shot);
        QCOMPARE(QDir(QFileInfo(shot).path()).entryList(QDir::Files).size(), 1);
        // a recording
        screen->record_toolbutton->click();
        QTRY_VERIFY(screen->capture->isRecording());
        QTRY_COMPARE(screen->record_toolbutton->text(), QString("Stop 0:01"));
        QVERIFY(QFileInfo::exists(logPath() + ".mp4"));
        screen->record_toolbutton->click();
        QCOMPARE(screen->record_toolbutton->text(), QString("Saving..."));
        QVERIFY(!screen->record_toolbutton->isEnabled());
        QTRY_VERIFY_WITH_TIMEOUT(screen->lastSaved().endsWith(".mp4"), 5000);
        QVERIFY(QFileInfo(screen->lastSaved()).fileName().startsWith("screenrecord_"));
        QVERIFY(QFileInfo(screen->lastSaved()).size() > 0);
        QCOMPARE(screen->record_toolbutton->text(), QString("Record"));
        QVERIFY(screen->record_toolbutton->isEnabled());
        // nothing left on the device
        QTRY_VERIFY(!QFileInfo::exists(logPath() + ".mp4"));
        QStringList calls;
        static const QRegularExpression stamp("apm_screen_\\d+");
        for (const QString &call : takeAdbCalls().split('\n', Qt::SkipEmptyParts).mid(1))
            calls << QString(call).replace(stamp, "apm_screen_N").replace(dataFolder, "DATA").replace(QRegularExpression("/[^/]+/screenrecord_\\d+_\\d+"), "/S/screenrecord_T");
        // (the two screenshots are one line: the calls come without duplicates)
        QCOMPARE(calls, (QStringList{
                     "-s 0123456789abcdef exec-out screencap -p",
                     "-s 0123456789abcdef shell screenrecord --time-limit 180 '/data/local/tmp/apm_screen_N.mp4'",
                     "-s 0123456789abcdef shell pkill -INT -f 'screenrecord .*/data/local/tmp/apm_screen_N\\.mp4'",
                     "-s 0123456789abcdef pull /data/local/tmp/apm_screen_N.mp4 DATA/S/screenrecord_T.mp4",
                     "-s 0123456789abcdef shell rm -f '/data/local/tmp/apm_screen_N.mp4'"}));
        // no device that answers: nothing to press
        screen->deviceChanged("0123456789abcdef", false);
        QVERIFY(!screen->screenshot_toolbutton->isEnabled() && !screen->record_toolbutton->isEnabled());
        screen->deviceChanged("0123456789abcdef", true);
        QSettings().remove("statsDir");
    }

    // several processes in one top monitor: the charts follow the one chosen, the process list's
    // "Monitor process" adds one while it runs (top starts again with it)
    void topSeveralProcesses()
    {
        TopMonitorView *view = container->adbViewer_cont->topMonitorView;
        auto *combo = w<QComboBox>("topChartProcessCombo");
        auto *button = w<QPushButton>("topStartStopButton");
        auto *model = w<QTableView>("topTable")->model();
        QSignalSpy chartsAgain(view, &TopMonitorView::chartProcessChanged);
        w<QToolButton>("topClearButton")->click();
        QVERIFY(!combo->isVisibleTo(view));
        takeAdbCalls();
        w<QLineEdit>("topFilterEdit")->setText("com.android.systemui, com.android.phone");
        button->click();
        QTRY_VERIFY_WITH_TIMEOUT(model->rowCount() >= 2, 15000);
        QVERIFY(combo->isVisibleTo(view));
        QStringList items;
        for (int i = 0; i < combo->count(); ++i)
            items << combo->itemText(i);
        QCOMPARE(items, QStringList({"com.android.systemui", "com.android.phone"}));
        QCOMPARE(combo->currentText(), QString("com.android.systemui"));
        QCOMPARE(chartsAgain.size(), 0);
        combo->setCurrentText("com.android.phone");
        QCOMPARE(chartsAgain.size(), 1);
        QCOMPARE(view->monitor->chartProcess(), QString("com.android.phone"));
        // one more from the process list
        view->monitorProcess("com.android.phone:remote");
        QTRY_COMPARE_WITH_TIMEOUT(view->monitor->processes().size(), 3, 10000);
        QTRY_COMPARE(button->text(), QString("Stop"));
        QCOMPARE(w<QLineEdit>("topFilterEdit")->text(), QString("com.android.systemui, com.android.phone, com.android.phone:remote"));
        QCOMPARE(combo->count(), 3);
        QCOMPARE(combo->currentText(), QString("com.android.phone"));
        // one it has already: nothing happens
        view->monitorProcess("com.android.phone");
        QCOMPARE(view->monitor->processes().size(), 3);
        // top of both runs (the fake adb writes its call once it runs)
        const auto log = [this] {
            QFile f(logPath());
            return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString();
        };
        QTRY_VERIFY_WITH_TIMEOUT(log().contains("grep --line-buffered -E '(com\\.android\\.systemui|com\\.android\\.phone|com\\.android\\.phone:remote)$|user.*sys'"), 10000);
        QVERIFY(log().contains("grep --line-buffered -E '(com\\.android\\.systemui|com\\.android\\.phone)$|user.*sys'"));
        button->click();
        QTRY_COMPARE_WITH_TIMEOUT(button->text(), QString("Start"), 5000);
        takeAdbCalls();
        w<QToolButton>("topClearButton")->click();
        // the tests after this one start top with the process of before
        w<QLineEdit>("topFilterEdit")->setText("com.android.systemui");
    }

    // was a known bug: the device's version and top were asked with the window blocked, a device slow to answer
    // (or hanging: up to a minute) froze it on every refresh, plug and change of device
    void slowDeviceDoesNotBlock()
    {
        takeAdbCalls();
        qputenv("FAKEADB_SLOW_GETPROP", "1.5");
        const auto restore = qScopeGuard([] { qunsetenv("FAKEADB_SLOW_GETPROP"); });
        // the window's event loop goes on while the device answers: the longest pause between two ticks
        QElapsedTimer sinceTick;
        qint64 longestPause = 0;
        QTimer ticks;
        connect(&ticks, &QTimer::timeout, this, [&] {
            longestPause = qMax(longestPause, sinceTick.restart());
        });
        sinceTick.start();
        ticks.start(50);
        QTest::mouseClick(w<QToolButton>("refreshDevicesButton"), Qt::LeftButton);
        settle();
        ticks.stop();
        // a stand-still at the very end has no tick after it
        longestPause = qMax(longestPause, sinceTick.elapsed());
        QVERIFY2(longestPause < 1000, qPrintable(QString("the window stood still for %1 ms").arg(longestPause)));
        QCOMPARE(w<QLabel>("androidVersionLabel")->text(), QString(" Android: 10 "));
        QCOMPARE(w<QLabel>("androidSdkLabel")->text(), QString(" SDK: 29 "));
        QVERIFY(takeAdbCalls().contains("top --version"));
    }

    void refreshDevicesKeepsMonitors()
    {
        takeAdbCalls();
        refreshDevices();
        QString out = "after first refresh: top " + w<QPushButton>("topStartStopButton")->text()
                      + ", dumpsys " + w<QPushButton>("dumpsysStartStopButton")->text() + '\n';
        refreshDevices();
        out += "after second refresh: top " + w<QPushButton>("topStartStopButton")->text()
               + ", dumpsys " + w<QPushButton>("dumpsysStartStopButton")->text() + '\n';
        APM_COMPARE_GOLDEN("ui_refresh", out + takeAdbCalls());
    }

    // with Log off no csv line is made, the charts still get a (empty) sample
    void logOff()
    {
        QTest::mouseClick(w<QToolButton>("topClearButton"), Qt::LeftButton);
        w<QCheckBox>("topLogCheck")->setChecked(false);
        auto *model = w<QTableView>("topTable")->model();
        QTest::mouseClick(w<QPushButton>("topStartStopButton"), Qt::LeftButton);
        QTRY_VERIFY_WITH_TIMEOUT(model->rowCount() >= 2, 15000);
        QTest::mouseClick(w<QPushButton>("topStartStopButton"), Qt::LeftButton);
        QTRY_COMPARE_WITH_TIMEOUT(w<QPushButton>("topStartStopButton")->text(), QString("Start"), 5000);
        w<QCheckBox>("topLogCheck")->setChecked(true);
        QStringList out;
        for (chartRealTime *chart : w<chartManager>("topCharts")->listCharts)
            for (int g = 0; g < chart->customPlot->graphCount(); g++)
                {
                    QCPGraph *graph = chart->customPlot->graph(g);
                    out << QString("%1/%2 last=%3").arg(chart->chartTitle(), graph->name())
                               .arg(graph->data()->size() > 0 ? QString::number((graph->data()->end() - 1)->value) : "-");
                }
        APM_COMPARE_GOLDEN("ui_logoff", out.join('\n') + '\n' + dumpTable("topTable", 1) + takeAdbCalls());
    }

    // Clear: top stops and empties, dumpsys only empties and keeps running
    void clearButtons()
    {
        auto *top = w<QTableView>("topTable")->model();
        auto *dumpsys = w<QTableView>("dumpsysTable")->model();
        // both stopped: Clear only empties the tables, so the rows waited for below are new ones
        QTest::mouseClick(w<QToolButton>("topClearButton"), Qt::LeftButton);
        QTest::mouseClick(w<QToolButton>("dumpsysClearButton"), Qt::LeftButton);
        QCOMPARE(top->rowCount() + dumpsys->rowCount(), 0);
        takeAdbCalls();
        QTest::mouseClick(w<QPushButton>("topStartStopButton"), Qt::LeftButton);
        QTRY_VERIFY_WITH_TIMEOUT(top->rowCount() >= 1, 15000);
        QTest::mouseClick(w<QToolButton>("topClearButton"), Qt::LeftButton);
        QTRY_COMPARE_WITH_TIMEOUT(w<QPushButton>("topStartStopButton")->text(), QString("Start"), 5000);
        QString out = QString("top after clear: %1 rows=%2 columns=%3\n").arg(w<QPushButton>("topStartStopButton")->text())
                          .arg(top->rowCount()).arg(top->columnCount());
        // top's calls now: its thread count question (asked in the background) could reach the log after dumpsys's
        out += takeAdbCalls();
        QTest::mouseClick(w<QPushButton>("dumpsysStartStopButton"), Qt::LeftButton);
        QTRY_VERIFY_WITH_TIMEOUT(dumpsys->rowCount() >= 1, 15000);
        QTest::mouseClick(w<QToolButton>("dumpsysClearButton"), Qt::LeftButton);
        out += QString("dumpsys after clear: %1 rows=%2 columns=%3\n").arg(w<QPushButton>("dumpsysStartStopButton")->text())
                   .arg(dumpsys->rowCount()).arg(dumpsys->columnCount());
        QTest::mouseClick(w<QPushButton>("dumpsysStartStopButton"), Qt::LeftButton);
        out += "dumpsys after stop: " + w<QPushButton>("dumpsysStartStopButton")->text() + '\n';
        APM_COMPARE_GOLDEN("ui_clear", out + takeAdbCalls());
    }

    // a monitor table sorted by a column: the new rows go to their sorted place (they were put at
    // the bottom) and the selected row stays selected
    void monitorTablesSortNewRows_data()
    {
        QTest::addColumn<QString>("prefix");
        QTest::newRow("top") << "top";
        QTest::newRow("dumpsys") << "dumpsys";
    }
    void monitorTablesSortNewRows()
    {
        QFETCH(QString, prefix);
        auto *table = w<QTableView>(qPrintable(prefix + "Table"));
        auto *button = w<QPushButton>(qPrintable(prefix + "StartStopButton"));
        auto *model = table->model();
        QTest::mouseClick(w<QToolButton>(qPrintable(prefix + "ClearButton")), Qt::LeftButton);
        w<QLineEdit>(qPrintable(prefix + "FilterEdit"))->setText("com.android.systemui");
        if (button->text() == "Start")
            QTest::mouseClick(button, Qt::LeftButton);
        QTRY_VERIFY_WITH_TIMEOUT(model->rowCount() >= 1, 15000);
        // newest first, by a click on the Time header
        table->sortByColumn(0, Qt::DescendingOrder);
        table->selectRow(0);
        const QString selected = model->index(0, 0).data().toString();
        QTRY_VERIFY_WITH_TIMEOUT(model->rowCount() >= 3, 20000);
        QTest::mouseClick(button, Qt::LeftButton);
        QTRY_COMPARE_WITH_TIMEOUT(button->text(), QString("Start"), 5000);
        QStringList shown;
        for (int r = 0; r < model->rowCount(); r++)
            shown << model->index(r, 0).data().toString();
        QStringList sorted = shown;
        std::sort(sorted.begin(), sorted.end(), std::greater<QString>());
        QCOMPARE(shown, sorted);
        const QModelIndexList rows = table->selectionModel()->selectedRows();
        QCOMPARE(rows.size(), 1);
        QCOMPARE(rows.first().data().toString(), selected);
        // the next tests see the table unsorted again
        table->clearSelection();
        table->horizontalHeader()->setSortIndicator(-1, Qt::AscendingOrder);
        QTest::mouseClick(w<QToolButton>(qPrintable(prefix + "ClearButton")), Qt::LeftButton);
        takeAdbCalls();
    }

    // force-stop and clearing the device's log say they were done only when the device said so
    void failedActionsNotDone()
    {
        FilesView *files = container->adbViewer_cont->filesView;
        QTableView *table = files->apps_tableview;
        QLabel *status = w<QLabel>("appsStatusLabel");
        QTRY_VERIFY_WITH_TIMEOUT(table->model()->rowCount() > 0, 5000);
        table->resize(800, 600);
        int row = -1;
        for (int r = 0; r < table->model()->rowCount(); ++r)
            if (table->model()->index(r, 0).data().toString() == "com.example.app1")
                row = r;
        QVERIFY(row >= 0);
        const auto forceStop = [&] {
            table->scrollTo(table->model()->index(row, 0));
            QTimer::singleShot(300, this, [] {
                auto *popup = qobject_cast<QMenu *>(QApplication::activePopupWidget());
                if (!popup)
                    return;
                for (QAction *action : popup->actions())
                    if (action->text() == "Force-stop")
                        {
                            popup->setActiveAction(action);
                            QTest::keyClick(popup, Qt::Key_Return);
                            return;
                        }
                popup->close();
            });
            status->clear();
            emit table->customContextMenuRequested(table->visualRect(table->model()->index(row, 0)).center());
        };
        const auto answered = [status] { return !status->text().isEmpty() && !status->text().endsWith("..."); };
        const auto toasts = [] {
            QStringList texts;
            for (QWidget *top : QApplication::topLevelWidgets())
                if (auto *label = qobject_cast<QLabel *>(top); label && label->isVisible() && (label->windowFlags() & Qt::ToolTip))
                    texts << label->text();
            return texts.join('|');
        };
        takeAdbCalls();
        // the next tests see neither the failures nor their adb calls
        const auto restore = qScopeGuard([this] { qunsetenv("FAKEADB_ACTIONS"); takeAdbCalls(); });
        // no answer at all (a timeout, adb not started), then adb's error
        for (const QString &failure : {QString("no answer from the device"), QString("error: device offline")})
            {
                qputenv("FAKEADB_ACTIONS", failure.startsWith("error") ? "offline" : "silent");
                forceStop();
                QTRY_VERIFY_WITH_TIMEOUT(answered(), 5000);
                QVERIFY2(!status->text().startsWith("Force-stopped"), qPrintable(status->text()));
                QCOMPARE(status->text(), "com.example.app1 not force-stopped: " + failure);
                w<QToolButton>("logcatClearDeviceButton")->click();
                QTRY_VERIFY(toasts().contains("The device's log is not cleared: " + failure));
                QVERIFY(!toasts().contains("The device's log is cleared"));
            }
        qunsetenv("FAKEADB_ACTIONS");
        forceStop();
        QTRY_VERIFY_WITH_TIMEOUT(answered(), 5000);
        QCOMPARE(status->text(), QString("Force-stopped com.example.app1"));
        w<QToolButton>("logcatClearDeviceButton")->click();
        QTRY_VERIFY(toasts().contains("The device's log is cleared"));
        const QString calls = takeAdbCalls();
        QVERIFY(calls.contains("-s 0123456789abcdef shell am force-stop com.example.app1; echo \"__APM_RC__ $?\"\n"));
        QVERIFY(calls.contains("-s 0123456789abcdef shell logcat -c; echo \"__APM_RC__ $?\"\n"));
    }

    // closed with logcat running (the last test: the window is gone after it): adb is stopped, not left to Qt's warning
    void closedWhileRunning()
    {
        QPlainTextEdit *all = w<QPlainTextEdit>("logcatAllText");
        all->clear();
        w<QCheckBox>("logcatEnableCheck")->click();
        QTRY_VERIFY_WITH_TIMEOUT(all->toPlainText().contains("FATAL EXCEPTION"), 10000);
        testutil::ProcessLeftRunning left;
        delete container;
        container = nullptr;
        QCOMPARE(left.warnings(), 0);
        takeAdbCalls();
    }

    void cleanupTestCase()
    {
        delete container;
        container = nullptr;
    }
};

QTEST_MAIN(TestUi)
#include "tst_ui.moc"
