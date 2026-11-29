/* Author: Yuriy Kuzin
 */
#include "processlistview.h"

#include <QApplication>
#include <QClipboard>
#include <QGuiApplication>
#include <QMessageBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMenu>
#include <QSettings>
#include <QTextStream>
#include "processactions.h"
#include "threadsdialog.h"

namespace {
//"NAME:a,%CPU:d"
const char kSortSetting[] = "processList/sort";
const char kIntervalSetting[] = "processList/interval";
const char kAsRootSetting[] = "processList/asRoot";
}

ProcessListView::ProcessListView(AdbClient *adbClient, const DeviceSession *deviceSession, QWidget *parent)
    : QGroupBox(parent), adb(adbClient), session(deviceSession)
{
    processList = new ProcessList(adbClient, deviceSession, this);
    processSort = new ProcessSortFilter(this);
    processSort->setSourceModel(processList->model());
    QList<ProcessSortFilter::SortKey> keys;
    const QStringList saved = QSettings().value(kSortSetting).toString().split(',', Qt::SkipEmptyParts);
    for (const QString &key : saved)
        {
            const int colon = key.lastIndexOf(':');
            if (colon > 0)
                {
                    keys.append({key.left(colon), key.mid(colon + 1) == "d" ? Qt::DescendingOrder : Qt::AscendingOrder});
                }
        }
    processSort->setSortKeys(keys);

    //processlist section
    //lineedit to show errors
    processListStatus_lineedit = new QLineEdit();
    processListStatus_lineedit->setObjectName("processListStatusEdit");
    processListStatus_lineedit->setReadOnly(true);
    processListStatus_lineedit->setVisible(false);
    //table to store proceses returned by top
    processList_tableview = new QTableView();
    processList_tableview->setObjectName("processListTable");
    processList_tableview->verticalHeader()->setDefaultSectionSize(20);
    processList_tableview->setSelectionBehavior(QAbstractItemView::SelectRows);
    processList_tableview->setEditTriggers(QAbstractItemView::NoEditTriggers);
    processList_tableview->setModel(processSort);

    QHeaderView *header = processList_tableview->horizontalHeader();
    header->setSectionsMovable(true);
    header->setDragEnabled(true);
    header->setDragDropMode(QAbstractItemView::InternalMove);
    //sorted by ProcessSortFilter: a click sorts by the column, Shift+click by one more
    header->setSectionsClickable(true);
    header->setSortIndicatorShown(true);
    header->setSortIndicator(-1, Qt::AscendingOrder);
    header->setToolTip(tr("Click to sort by the column, again for the other way round.\n"
                          "Shift+click (or Ctrl+click) to sort by one more column."));
    processList_tableview->setContextMenuPolicy(Qt::CustomContextMenu);
    //button to get list of processes
    refreshProcessList_pushbutton = new QPushButton();
    refreshProcessList_pushbutton->setObjectName("processListRefreshButton");
    refreshProcessList_pushbutton->setText(tr("Refresh"));
    processFilter_lineedit = new QLineEdit();
    processFilter_lineedit->setObjectName("processListFilterEdit");
    processFilter_lineedit->setPlaceholderText(tr("Filter: a name, user, PID..."));
    processFilter_lineedit->setToolTip(tr("Shows the processes where any column contains this text"));
    processFilter_lineedit->setClearButtonEnabled(true);
    autoRefresh_checkbox = new QCheckBox(tr("Auto"));
    autoRefresh_checkbox->setObjectName("processListAutoCheck");
    autoRefresh_checkbox->setToolTip(tr("Update the list again and again, keeping the sort, filter and selection"));
    autoRefreshInterval_spinbox = new QSpinBox();
    autoRefreshInterval_spinbox->setObjectName("processListIntervalSpin");
    autoRefreshInterval_spinbox->setRange(1, 60);
    autoRefreshInterval_spinbox->setSuffix(tr(" s"));
    autoRefreshInterval_spinbox->setToolTip(tr("Pause between updates"));
    autoRefreshInterval_spinbox->setValue(QSettings().value(kIntervalSetting, 3).toInt());
    processCount_label = new QLabel();
    processCount_label->setObjectName("processListCountLabel");

    //list of process section composing
    QGridLayout *processlist_gridlayout = new QGridLayout();
    setLayout(processlist_gridlayout);
    QHBoxLayout *top_layout = new QHBoxLayout();
    top_layout->addWidget(refreshProcessList_pushbutton);
    top_layout->addWidget(autoRefresh_checkbox);
    top_layout->addWidget(autoRefreshInterval_spinbox);
    top_layout->addWidget(processFilter_lineedit, 1);
    top_layout->addWidget(processCount_label);
    processlist_gridlayout->addLayout(top_layout, 0, 0);
    processlist_gridlayout->addWidget(processList_tableview, 1, 0);
    processlist_gridlayout->addWidget(processListStatus_lineedit, 2, 0);

    //refresh process list button connect
    connect(refreshProcessList_pushbutton, &QPushButton::clicked, this, &ProcessListView::getProcesslist);
    connect(processList, &ProcessList::updated, this, &ProcessListView::onUpdated);
    connect(autoRefresh_checkbox, &QCheckBox::toggled, this, [this](bool on)
    {
        refreshProcessList_pushbutton->setEnabled(!on);
        if (on)
            {
                processListStatus_lineedit->setVisible(false);
                processList->startStreaming(autoRefreshInterval_spinbox->value());
            }
        else
            {
                processList->stopStreaming();
            }
    });
    connect(autoRefreshInterval_spinbox, &QSpinBox::valueChanged, this, [this](int seconds)
    {
        QSettings().setValue(kIntervalSetting, seconds);
        if (autoRefresh_checkbox->isChecked())
            {
                processList->startStreaming(seconds);
            }
    });
    connect(processList, &ProcessList::streamStopped, this, [this](const QString &why)
    {
        processListStatus_lineedit->setText(tr("Auto-update stopped: %1").arg(why));
        processListStatus_lineedit->setVisible(true);
        const QSignalBlocker blocker(autoRefresh_checkbox);
        autoRefresh_checkbox->setChecked(false);
        refreshProcessList_pushbutton->setEnabled(true);
    });
    connect(processFilter_lineedit, &QLineEdit::textChanged, this, [this](const QString &text)
    {
        processSort->setFilterFixedString(text.trimmed());
        showCount();
    });
    connect(header, &QHeaderView::sectionClicked, this, [this](int column)
    {
        const Qt::KeyboardModifiers modifiers = QApplication::keyboardModifiers();
        processSort->headerClicked(column, modifiers & (Qt::ShiftModifier | Qt::ControlModifier));
        showSortIndicator();
        saveSortKeys();
    });
    //right click and menu handler for process list table
    connect(processList_tableview, &QTableView::customContextMenuRequested, this, &ProcessListView::ShowContextMenu_processList_tableview);
}

/* Function to get process list by executing top command
 * merged into the model: the sort, the selection and the scroll stay
 */
void ProcessListView::getProcesslist()
{
    processList->refresh();
}

void ProcessListView::deviceChanged()
{
    if (!autoRefresh_checkbox->isChecked())
        {
            return;
        }
    //no device while the list of devices is read again: waits, still on, for the next one
    if (processList->hasDevice())
        {
            processList->startStreaming(autoRefreshInterval_spinbox->value());
        }
    else
        {
            processList->stopStreaming();
        }
}

void ProcessListView::onUpdated(bool columnsChanged)
{
    processSort->applySort();
    if (columnsChanged)
        {
            processList_tableview->resizeColumnsToContents();
        }
    showSortIndicator();
    showCount();
    processListStatus_lineedit->setVisible(false);
}

/* show custom menu when right click on process list table
 * monitor - will start dumpsys timer and top process to monitor and collect the data
 * and what a task manager does: threads, end (TERM/KILL), pause/resume, priority, force-stop of an app
 */
void ProcessListView::ShowContextMenu_processList_tableview(const QPoint &pos)
{
    const QModelIndex at = processList_tableview->indexAt(pos);
    if (at.isValid())
        {
            processList_tableview->selectionModel()->setCurrentIndex(at, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
        }
    const int rowid = processList_tableview->selectionModel()->currentIndex().row();
    if (rowid < 0)
        {
            return;
        }
    const QString name = cell(rowid, "name");
    const qint64 pid = cell(rowid, "pid").toLongLong();
    const QString package = ProcessActions::packageOf(name);
    bool hasNice = false;
    const int nice = cell(rowid, "ni").toInt(&hasNice);

    QPoint globalPos = processList_tableview->viewport()->mapToGlobal(pos);
    QMenu myMenu;
    myMenu.setToolTipsVisible(true);
    QAction *title = myMenu.addAction(QString("%1 (%2)").arg(name, QString::number(pid)));
    title->setEnabled(false);
    myMenu.addSeparator();
    QAction *monitor = myMenu.addAction(tr("Monitor Process"));
    QAction *threads = myMenu.addAction(tr("Threads..."));
    threads->setToolTip(tr("The threads of the process and the CPU each uses"));
    QAction *openFiles = myMenu.addAction(tr("Open files..."));
    openFiles->setToolTip(tr("The files it opens and closes, how much it reads and writes (Files tab; another app's needs root)"));
    myMenu.addSeparator();
    QAction *terminate = myMenu.addAction(tr("End (terminate)"));
    terminate->setToolTip(tr("SIGTERM: asks the process to end"));
    QAction *kill = myMenu.addAction(tr("Kill"));
    kill->setToolTip(tr("SIGKILL: ends it at once"));
    QAction *pause = myMenu.addAction(tr("Pause"));
    pause->setToolTip(tr("SIGSTOP: the process stops running until resumed"));
    QAction *resume = myMenu.addAction(tr("Resume"));
    resume->setToolTip(tr("SIGCONT: a paused process runs again"));
    QMenu *priority = myMenu.addMenu(tr("Priority"));
    const QList<QPair<QString, int>> levels{{tr("Highest"), -20}, {tr("High"), -10}, {tr("Above normal"), -5}, {tr("Normal"), 0},
                                            {tr("Below normal"), 5}, {tr("Low"), 10}, {tr("Lowest"), 19}};
    QHash<QAction *, int> niceOf;
    for (const auto &level : levels)
        {
            QAction *action = priority->addAction(QString("%1 (nice %2)").arg(level.first).arg(level.second));
            action->setCheckable(true);
            action->setChecked(hasNice && nice == level.second);
            niceOf.insert(action, level.second);
        }
    priority->setToolTipsVisible(true);
    priority->setToolTip(tr("Without root only the shell's own processes (the ones it started) can be changed"));
    QAction *forceStop = myMenu.addAction(tr("Force-stop app"));
    forceStop->setToolTip(tr("am force-stop %1: the app and all its processes end (no root needed)").arg(package));
    forceStop->setVisible(!package.isEmpty());
    myMenu.addSeparator();
    QAction *copyPid = myMenu.addAction(tr("Copy PID"));
    QAction *copyName = myMenu.addAction(tr("Copy name"));
    myMenu.addSeparator();
    QAction *asRoot = myMenu.addAction(tr("As root (su)"));
    asRoot->setCheckable(true);
    asRoot->setChecked(actionsAsRoot());
    asRoot->setToolTip(tr("Run the actions above with su (rooted devices): needed for other users' processes"));

    QAction *selectedItem = myMenu.exec(globalPos);
    if (!selectedItem)
        {
            return;
        }
    using ProcessActions::Signal;
    const auto send = [this, pid, name](Signal signal, const QString &what)
    {
        runAction(ProcessActions::signalCommand(pid, signal), what.arg(name, QString::number(pid)));
    };
    if (selectedItem == monitor)
        {
            QTextStream cout(stdout);
            cout << name << Qt::endl;
            emit monitorRequested(name);
        }
    else if (selectedItem == openFiles)
        {
            emit openFilesRequested(name);
        }
    else if (selectedItem == threads)
        {
            auto *dialog = new ThreadsDialog(adb, session->serial, pid, name, window());
            dialog->show();
        }
    else if (selectedItem == terminate || selectedItem == kill)
        {
            if (isCritical(name)
                && QMessageBox::warning(this, tr("End %1").arg(name), tr("%1 is a part of Android: the device restarts (or misbehaves) when it ends.\nEnd it anyway?").arg(name),
                                        QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
                {
                    return;
                }
            send(selectedItem == kill ? Signal::Kill : Signal::Terminate, selectedItem == kill ? tr("Killed %1 (%2)") : tr("Asked %1 (%2) to end"));
        }
    else if (selectedItem == pause)
        {
            send(Signal::Stop, tr("Paused %1 (%2)"));
        }
    else if (selectedItem == resume)
        {
            send(Signal::Continue, tr("Resumed %1 (%2)"));
        }
    else if (niceOf.contains(selectedItem))
        {
            const int value = niceOf.value(selectedItem);
            runAction(ProcessActions::niceCommand(pid, value), tr("Priority of %1 (%2) set to nice %3").arg(name, QString::number(pid), QString::number(value)));
        }
    else if (selectedItem == forceStop)
        {
            runAction(ProcessActions::forceStopCommand(package), tr("Force-stopped %1").arg(package));
        }
    else if (selectedItem == copyPid)
        {
            QGuiApplication::clipboard()->setText(QString::number(pid));
        }
    else if (selectedItem == copyName)
        {
            QGuiApplication::clipboard()->setText(name);
        }
    else if (selectedItem == asRoot)
        {
            QSettings().setValue(kAsRootSetting, asRoot->isChecked());
        }
}

bool ProcessListView::actionsAsRoot() const
{
    return QSettings().value(kAsRootSetting, false).toBool();
}

QString ProcessListView::cell(int row, const QString &column) const
{
    const int columnid = processList->headerIdByName(column);
    return columnid < 0 ? QString() : processSort->index(row, columnid).data().toString();
}

void ProcessListView::runAction(const QString &command, const QString &what)
{
    const QString shell = ProcessActions::withExitCode(actionsAsRoot() ? ProcessActions::asRoot(command) : command);
    QTextStream(stdout) << "process action: " << shell << Qt::endl;
    adb->executeAsync("-s " + session->serial + " shell " + shell, this, [this, what](const QString &output)
    {
        const ProcessActions::Outcome outcome = ProcessActions::interpret(output);
        QString text = what;
        if (outcome.noRoot)
            {
                text = tr("Not done: su is not on this device (untick \"As root\" in the menu)");
            }
        else if (outcome.needsRoot)
            {
                text = tr("Not permitted: the process belongs to another user. Root is needed (\"As root\" in the menu); "
                          "an app can be ended with Force-stop.");
            }
        else if (outcome.gone)
            {
                text = tr("Not done: the process has ended already");
            }
        else if (!outcome.ok)
            {
                text = tr("Not done: %1").arg(outcome.message.isEmpty() ? tr("no answer from the device") : outcome.message);
            }
        processListStatus_lineedit->setText(text);
        processListStatus_lineedit->setVisible(true);
        emit actionDone(text, outcome.ok);
        //the list shows what changed (auto-update does it by itself)
        if (!autoRefresh_checkbox->isChecked())
            {
                getProcesslist();
            }
    });
}

bool ProcessListView::isCritical(const QString &name)
{
    static const QStringList critical{"init", "zygote", "zygote64", "system_server", "surfaceflinger", "servicemanager",
                                      "hwservicemanager", "vold", "logd", "lmkd", "ueventd", "adbd"};
    return critical.contains(name) || name == "/init" || name.startsWith("/system/bin/surfaceflinger");
}

void ProcessListView::showSortIndicator()
{
    processList_tableview->horizontalHeader()->setSortIndicator(processSort->primaryColumn(), processSort->primaryOrder());
}

void ProcessListView::showCount()
{
    const int all = processList->model()->rowCount();
    const int shown = processSort->rowCount();
    processCount_label->setText(shown == all ? tr("Processes: %1").arg(all) : tr("Shown: %1 of %2").arg(shown).arg(all));
}

void ProcessListView::saveSortKeys() const
{
    QStringList keys;
    for (const ProcessSortFilter::SortKey &key : processSort->sortKeys())
        {
            keys << key.column + (key.order == Qt::DescendingOrder ? ":d" : ":a");
        }
    QSettings().setValue(kSortSetting, keys.join(','));
}
