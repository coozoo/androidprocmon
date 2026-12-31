/* Author: Yuriy Kuzin
 */
#include "filesview.h"

#include <QClipboard>
#include <QCheckBox>
#include <QDateTime>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QPushButton>
#include <QMenu>
#include <QMessageBox>
#include <QMimeData>
#include <QSettings>
#include <QScrollBar>
#include <QShowEvent>
#include <QSplitter>
#include <QVBoxLayout>
#include "apppaths.h"
#include "filesystem.h"
#include "loadbardelegate.h"
#include "processactions.h"
#include "tablefit.h"
#include "savedtoast.h"
#include "textfile.h"

namespace {
const int kSortRole = Qt::UserRole + 2;

//the events whose path contains the filter; reads and closes (most of a folder's events) only when asked
class EventsFilter : public QSortFilterProxyModel
{
public:
    using QSortFilterProxyModel::QSortFilterProxyModel;
    void setText(const QString &value)
    {
        change([&]() { text = value; });
    }
    void setNoise(bool shown)
    {
        change([&]() { noise = shown; });
    }

protected:
    bool filterAcceptsRow(int row, const QModelIndex &parent) const override
    {
        const QAbstractItemModel *model = sourceModel();
        const QString codes = model->index(row, 1, parent).data(FileActivityMonitor::codesRole).toString();
        if (!noise && !codes.isEmpty() && codes.count('a') + codes.count('0') == codes.size())
            {
                return false;
            }
        return text.isEmpty() || model->index(row, 2, parent).data().toString().contains(text, Qt::CaseInsensitive);
    }

private:
    //invalidateFilter() is deprecated since Qt 6.10, its successor isn't in 6.2 (the Linux packages' Qt)
    template<typename Change> void change(Change apply)
    {
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
        beginFilterChange();
        apply();
        endFilterChange();
#else
        apply();
        invalidateFilter();
#endif
    }

    QString text;
    bool noise = false;
};

void setUpTable(QTableView *table)
{
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(20);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->horizontalHeader()->setStretchLastSection(true);
}

/* uninstalling asks with a box to tick: Enter or a quick click on a default button can't remove an app.
 * A system app is removed for the phone's user and can be put back (Restore system app...)
 */
bool confirmUninstall(QWidget *parent, const QString &package, const QString &serial, bool systemApp)
{
    QDialog dialog(parent);
    dialog.setObjectName("uninstallDialog");
    dialog.setWindowTitle(FilesView::tr("Uninstall %1").arg(package));
    auto *text = new QLabel(systemApp
        ? FilesView::tr("<b>%1</b> is a part of the system of %2.<br><br>It is removed for the phone's user "
                        "(pm uninstall --user 0) and its data goes; its copy in the system stays, so "
                        "\"Restore system app...\" (or a factory reset) brings it back.<br><br>"
                        "Without some parts of the system the phone can misbehave or not start: "
                        "remove only what you know.").arg(package.toHtmlEscaped(), serial.toHtmlEscaped())
        : FilesView::tr("<b>%1</b> is uninstalled from %2 (pm uninstall).<br><br>Its data goes with it.")
              .arg(package.toHtmlEscaped(), serial.toHtmlEscaped()));
    text->setWordWrap(true);
    text->setTextFormat(Qt::RichText);
    auto *sure = new QCheckBox(FilesView::tr("Yes, uninstall %1").arg(package));
    sure->setObjectName("uninstallConfirmCheck");
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Cancel);
    QPushButton *remove = buttons->addButton(FilesView::tr("Uninstall"), QDialogButtonBox::DestructiveRole);
    remove->setObjectName("uninstallButton");
    remove->setEnabled(false);
    remove->setAutoDefault(false);
    buttons->button(QDialogButtonBox::Cancel)->setDefault(true);
    QObject::connect(sure, &QCheckBox::toggled, remove, &QPushButton::setEnabled);
    QObject::connect(remove, &QPushButton::clicked, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    auto *layout = new QVBoxLayout(&dialog);
    layout->addWidget(text);
    layout->addWidget(sure);
    layout->addWidget(buttons);
    dialog.resize(460, dialog.sizeHint().height());
    return dialog.exec() == QDialog::Accepted && sure->isChecked();
}

//bytes shown readable, sorted as numbers
QStandardItem *sizeItem(double bytes)
{
    auto *item = new QStandardItem(bytes < 0 ? QString() : FileSystem::formatBytes(bytes));
    item->setData(bytes, kSortRole);
    item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    return item;
}

QStandardItem *textItem(const QString &text)
{
    auto *item = new QStandardItem(text);
    item->setData(text, kSortRole);
    return item;
}
}

FilesView::FilesView(AdbClient *adbClient, const DeviceSession *deviceSession, QWidget *parent)
    : QWidget(parent), adb(adbClient), session(deviceSession)
{
    activity = new FileActivityMonitor(adbClient, this);
    diskIo = new DiskIoMonitor(adbClient, deviceSession, this);
    tabs = new QTabWidget();
    tabs->setObjectName("filesTabs");
    tabs->addTab(activityPage(), tr("File activity"));
    tabs->addTab(partitionsPage(), tr("Partitions"));
    tabs->addTab(diskPage(), tr("Disk I/O"));
    tabs->addTab(appsPage(), tr("Apps"));
    browser = new FileBrowserView(adbClient, deviceSession);
    tabs->addTab(browser, tr("Browse"));
    connect(browser, &FileBrowserView::watchFolder, this, &FilesView::watchFolder);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(tabs);
    connect(tabs, &QTabWidget::currentChanged, this, &FilesView::readShownTab);
}

QWidget *FilesView::activityPage()
{
    mode_combobox = new QComboBox();
    mode_combobox->setObjectName("filesModeCombo");
    mode_combobox->addItem(tr("Folder"));
    mode_combobox->addItem(tr("Process"));
    mode_combobox->setToolTip(tr("Folder: what happens to its files (any app, no root needed for shared storage)\n"
                                 "Process: the files it has open (another app's needs root)"));
    target_combobox = new QComboBox();
    target_combobox->setObjectName("filesTargetCombo");
    target_combobox->setEditable(true);
    target_combobox->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    subfolders_checkbox = new QCheckBox(tr("Subfolders"));
    subfolders_checkbox->setObjectName("filesSubfoldersCheck");
    subfolders_checkbox->setChecked(true);
    subfolders_checkbox->setToolTip(tr("Its subfolders too (at most 500; the ones made later are not watched)"));
    interval_spinbox = new QSpinBox();
    interval_spinbox->setObjectName("filesIntervalSpin");
    interval_spinbox->setRange(1, 60);
    interval_spinbox->setValue(2);
    interval_spinbox->setSuffix(tr(" s"));
    interval_spinbox->setToolTip(tr("How often the open files are read (a file open for less time may not be seen)"));
    root_checkbox = new QCheckBox(tr("As root"));
    root_checkbox->setObjectName("filesRootCheck");
    root_checkbox->setToolTip(tr("With su (rooted devices): apps' own folders (/data/data/...) and other apps' open files.\n"
                                 "Without it a debuggable app's are read as the app (run-as)"));
    start_pushbutton = new QPushButton(tr("Start"));
    start_pushbutton->setObjectName("filesStartButton");
    filter_lineedit = new QLineEdit();
    filter_lineedit->setObjectName("filesFilterEdit");
    filter_lineedit->setPlaceholderText(tr("Filter: a part of the path"));
    filter_lineedit->setClearButtonEnabled(true);
    noise_checkbox = new QCheckBox(tr("Reads and closes"));
    noise_checkbox->setObjectName("filesNoiseCheck");
    noise_checkbox->setToolTip(tr("Also the events of files only read or closed without writing (there are a lot of them)"));
    clear_toolbutton = new QToolButton();
    clear_toolbutton->setObjectName("filesClearButton");
    clear_toolbutton->setIcon(QIcon(QPixmap(":/images/cleaning.png")));
    clear_toolbutton->setToolTip(tr("Clear the events"));
    save_toolbutton = new QToolButton();
    save_toolbutton->setObjectName("filesSaveButton");
    save_toolbutton->setIcon(QIcon(QPixmap(":/images/disc-floopy.png")));
    save_toolbutton->setToolTip(tr("Save the events shown as csv into this run's data folder"));
    status_label = new QLabel();
    status_label->setObjectName("filesStatusLabel");
    status_label->setWordWrap(true);

    eventsFilter = new EventsFilter(this);
    eventsFilter->setSourceModel(activity->events());
    events_tableview = new QTableView();
    events_tableview->setObjectName("filesEventsTable");
    events_tableview->setModel(eventsFilter);
    setUpTable(events_tableview);
    openFiles_tableview = new QTableView();
    openFiles_tableview->setObjectName("filesOpenTable");
    openFiles_tableview->setModel(activity->openFiles());
    setUpTable(openFiles_tableview);

    auto *row1 = new QHBoxLayout();
    row1->addWidget(mode_combobox);
    row1->addWidget(target_combobox, 1);
    row1->addWidget(subfolders_checkbox);
    row1->addWidget(interval_spinbox);
    row1->addWidget(root_checkbox);
    row1->addWidget(start_pushbutton);
    auto *row2 = new QHBoxLayout();
    row2->addWidget(filter_lineedit, 1);
    row2->addWidget(noise_checkbox);
    row2->addWidget(clear_toolbutton);
    row2->addWidget(save_toolbutton);
    auto *splitter = new QSplitter(Qt::Vertical);
    splitter->addWidget(events_tableview);
    splitter->addWidget(openFiles_tableview);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 1);
    auto *page = new QWidget();
    auto *layout = new QVBoxLayout(page);
    layout->addLayout(row1);
    layout->addLayout(row2);
    layout->addWidget(status_label);
    layout->addWidget(splitter, 1);

    connect(mode_combobox, &QComboBox::currentIndexChanged, this, &FilesView::updateMode);
    connect(start_pushbutton, &QPushButton::clicked, this, &FilesView::startStop);
    connect(filter_lineedit, &QLineEdit::textChanged, this, [this](const QString &text) { static_cast<EventsFilter *>(eventsFilter)->setText(text); });
    connect(noise_checkbox, &QCheckBox::toggled, this, [this](bool shown) { static_cast<EventsFilter *>(eventsFilter)->setNoise(shown); });
    connect(clear_toolbutton, &QToolButton::clicked, activity, &FileActivityMonitor::clearEvents);
    connect(save_toolbutton, &QToolButton::clicked, this, &FilesView::saveEvents);
    connect(activity, &FileActivityMonitor::status, status_label, &QLabel::setText);
    connect(activity, &FileActivityMonitor::started, this, [this]()
    {
        start_pushbutton->setText(tr("Stop"));
        for (QWidget *widget : {static_cast<QWidget *>(mode_combobox), static_cast<QWidget *>(target_combobox),
                                static_cast<QWidget *>(subfolders_checkbox), static_cast<QWidget *>(interval_spinbox), static_cast<QWidget *>(root_checkbox)})
            {
                widget->setEnabled(false);
            }
        emit runningChanged(true);
    });
    connect(activity, &FileActivityMonitor::stopped, this, [this](const QString &why)
    {
        start_pushbutton->setText(tr("Start"));
        for (QWidget *widget : {static_cast<QWidget *>(mode_combobox), static_cast<QWidget *>(target_combobox),
                                static_cast<QWidget *>(subfolders_checkbox), static_cast<QWidget *>(interval_spinbox), static_cast<QWidget *>(root_checkbox)})
            {
                widget->setEnabled(true);
            }
        if (!why.isEmpty())
            {
                status_label->setText(tr("Stopped: %1").arg(why));
            }
        emit runningChanged(false);
    });
    connect(activity, &FileActivityMonitor::eventsAdded, this, [this]()
    {
        //the newest seen, unless the user scrolled up
        if (events_tableview->verticalScrollBar()->value() >= events_tableview->verticalScrollBar()->maximum() - 2)
            {
                events_tableview->scrollToBottom();
            }
        if (events_tableview->horizontalHeader()->sectionSize(0) < 60)
            {
                events_tableview->resizeColumnsToContents();
            }
    });
    updateMode();
    return page;
}

void FilesView::updateMode()
{
    const bool folder = mode_combobox->currentIndex() == 0;
    const QString typed = target_combobox->currentText();
    target_combobox->clear();
    if (folder)
        {
            target_combobox->addItems({"/sdcard", "/sdcard/Download", "/sdcard/DCIM", "/sdcard/Android/data", "/data/local/tmp"});
            target_combobox->lineEdit()->setPlaceholderText(tr("Folder on the device"));
            target_combobox->setToolTip(tr("An app's own folder: /sdcard/Android/data/<package> (no root), "
                                           "/data/data/<package> (root, or run-as for a debuggable app)"));
        }
    else
        {
            target_combobox->lineEdit()->setPlaceholderText(tr("Process name (or \"Open files...\" in the process list)"));
            target_combobox->setToolTip(tr("Every process with this name; a restarted app is found again.\n"
                                           "Without root only the shell's own processes and debuggable apps (run-as) can be read"));
        }
    if (!typed.isEmpty() && typed.startsWith('/') == folder)
        {
            target_combobox->setEditText(typed);
        }
    subfolders_checkbox->setVisible(folder);
    interval_spinbox->setVisible(!folder);
    openFiles_tableview->setVisible(!folder);
}

void FilesView::startStop()
{
    if (activity->isRunning())
        {
            activity->stop();
            return;
        }
    const QString target = target_combobox->currentText().trimmed();
    if (target.isEmpty() || session->serial.isEmpty())
        {
            status_label->setText(target.isEmpty() ? tr("What to watch?") : tr("No device"));
            return;
        }
    if (mode_combobox->currentIndex() == 0)
        {
            activity->watchFolder(session->serial, target, subfolders_checkbox->isChecked(), root_checkbox->isChecked());
        }
    else
        {
            activity->watchProcess(session->serial, target, interval_spinbox->value(), root_checkbox->isChecked());
        }
}

void FilesView::monitorProcess(const QString &name, bool asRoot)
{
    tabs->setCurrentIndex(0);
    if (activity->isRunning())
        {
            activity->stop();
        }
    mode_combobox->setCurrentIndex(1);
    target_combobox->setEditText(name);
    root_checkbox->setChecked(asRoot);
    startStop();
}

void FilesView::watchFolder(const QString &folder, bool asRoot)
{
    tabs->setCurrentIndex(0);
    if (activity->isRunning())
        {
            activity->stop();
        }
    mode_combobox->setCurrentIndex(0);
    target_combobox->setEditText(folder);
    root_checkbox->setChecked(asRoot);
    startStop();
}

void FilesView::browse(const QString &folder)
{
    tabs->setCurrentWidget(browser);
    browser->open(folder);
}

void FilesView::saveEvents()
{
    const QString folder = AppPaths::sessionDir(sessionFolder);
    QDir().mkpath(folder);
    const QString path = folder + "file_activity_" + QDateTime::currentDateTime().toString("yyyy-MM-dd_hh.mm.ss") + ".csv";
    const auto csv = [](QString value)
    {
        return value.contains(',') || value.contains('"') ? "\"" + value.replace("\"", "\"\"") + "\"" : value;
    };
    QByteArray data = "Time,Event,Path,PID\n";
    for (int row = 0; row < eventsFilter->rowCount(); ++row)
        {
            QStringList cells;
            for (int column = 0; column < 4; ++column)
                {
                    cells << csv(eventsFilter->index(row, column).data().toString());
                }
            data += (cells.join(',') + "\n").toUtf8();
        }
    QString error;
    if (!TextFile::save(path, data, &error, QIODevice::Text))
        {
            notify::showSavedToast(this, tr("Not saved: %1").arg(error));
            return;
        }
    notify::showSavedToast(this, tr("Saved %n event(s) → %1", "", eventsFilter->rowCount()).arg(QDir::toNativeSeparators(path)), path);
}

QWidget *FilesView::partitionsPage()
{
    partitionsRefresh_pushbutton = new QPushButton(tr("Refresh"));
    partitionsRefresh_pushbutton->setObjectName("partitionsRefreshButton");
    partitionsAll_checkbox = new QCheckBox(tr("All"));
    partitionsAll_checkbox->setObjectName("partitionsAllCheck");
    partitionsAll_checkbox->setToolTip(tr("Also the ones in memory (tmpfs, rootfs) and the ones shown twice under other names"));
    partitions_model = new QStandardItemModel(0, 0, this);
    partitions_model->setHorizontalHeaderLabels({tr("Mounted on"), tr("Device"), tr("Type"), tr("Mode"), tr("Size"), tr("Used"), tr("Free"), tr("Use %")});
    auto *sort = new QSortFilterProxyModel(this);
    sort->setSourceModel(partitions_model);
    sort->setSortRole(kSortRole);
    partitions_tableview = new QTableView();
    partitions_tableview->setObjectName("partitionsTable");
    partitions_tableview->setModel(sort);
    partitions_tableview->setSortingEnabled(true);
    partitions_tableview->sortByColumn(0, Qt::AscendingOrder);
    partitions_tableview->setItemDelegateForColumn(7, new LoadBarDelegate(partitions_tableview));
    setUpTable(partitions_tableview);
    auto *toolbar = new QHBoxLayout();
    toolbar->addWidget(partitionsRefresh_pushbutton);
    toolbar->addWidget(partitionsAll_checkbox);
    toolbar->addStretch(1);
    auto *page = new QWidget();
    auto *layout = new QVBoxLayout(page);
    layout->addLayout(toolbar);
    layout->addWidget(partitions_tableview);
    connect(partitionsRefresh_pushbutton, &QPushButton::clicked, this, &FilesView::refreshPartitions);
    connect(partitionsAll_checkbox, &QCheckBox::toggled, this, &FilesView::refreshPartitions);
    return page;
}

void FilesView::refreshPartitions()
{
    partitionsStale = false;
    if (!usableDevice)
        {
            partitions_model->setRowCount(0);
            return;
        }
    const int number = ++partitionsRequest;
    adb->executeAsync("-s " + session->serial + " shell " + FileSystem::partitionsCommand(), this, [this, number](const QString &output)
    {
        if (number != partitionsRequest)
            {
                return;
            }
        partitions_model->setRowCount(0);
        const bool all = partitionsAll_checkbox->isChecked();
        QStringList devices;
        for (const FileSystem::Partition &partition : FileSystem::parsePartitions(output))
            {
                const bool memory = partition.type == "tmpfs" || partition.type == "rootfs" || partition.type == "ramfs";
                //the same storage under another name (sdcardfs / fuse views of /data/media)
                const bool again = devices.contains(partition.device);
                devices << partition.device;
                if (!all && (memory || again))
                    {
                        continue;
                    }
                auto *percent = new QStandardItem();
                const double use = 100.0 * partition.usedKb / partition.sizeKb;
                percent->setData(qRound(use), Qt::DisplayRole);
                percent->setData(use, kSortRole);
                partitions_model->appendRow({textItem(partition.mount), textItem(partition.device), textItem(partition.type),
                                             textItem(partition.readOnly ? "ro" : "rw"), sizeItem(partition.sizeKb * 1024),
                                             sizeItem(partition.usedKb * 1024), sizeItem(partition.freeKb * 1024), percent});
            }
        partitions_tableview->resizeColumnsToContents();
    });
}

QWidget *FilesView::diskPage()
{
    diskStart_pushbutton = new QPushButton(tr("Start"));
    diskStart_pushbutton->setObjectName("diskStartButton");
    diskStart_pushbutton->setToolTip(tr("Read and write rate of each disk, from /proc/diskstats"));
    diskInterval_spinbox = new QSpinBox();
    diskInterval_spinbox->setObjectName("diskIntervalSpin");
    diskInterval_spinbox->setRange(1, 60);
    diskInterval_spinbox->setValue(2);
    diskInterval_spinbox->setSuffix(tr(" s"));
    diskLog_checkbox = new QCheckBox(tr("Log"));
    diskLog_checkbox->setObjectName("diskLogCheck");
    diskLog_checkbox->setChecked(true);
    diskLog_checkbox->setToolTip(tr("Write diskio.csv into this run's data folder"));
    diskStatus_label = new QLabel();
    diskStatus_label->setObjectName("diskStatusLabel");
    disk_tableview = new QTableView();
    disk_tableview->setObjectName("diskTable");
    disk_tableview->setModel(diskIo->model());
    setUpTable(disk_tableview);
    diskCharts_scrollarea = new QScrollArea();
    diskCharts_scrollarea->setObjectName("diskChartsArea");
    diskCharts_scrollarea->setWidgetResizable(true);
    auto *toolbar = new QHBoxLayout();
    toolbar->addWidget(diskStart_pushbutton);
    toolbar->addWidget(diskInterval_spinbox);
    toolbar->addWidget(diskLog_checkbox);
    toolbar->addWidget(diskStatus_label, 1);
    auto *splitter = new QSplitter(Qt::Vertical);
    splitter->addWidget(disk_tableview);
    splitter->addWidget(diskCharts_scrollarea);
    splitter->setStretchFactor(1, 3);
    auto *page = new QWidget();
    auto *layout = new QVBoxLayout(page);
    layout->addLayout(toolbar);
    layout->addWidget(splitter, 1);
    connect(diskStart_pushbutton, &QPushButton::clicked, this, [this]()
    {
        if (diskIo->isRunning())
            {
                diskIo->stop();
            }
        else if (usableDevice)
            {
                diskIo->start(diskInterval_spinbox->value());
            }
    });
    connect(diskInterval_spinbox, &QSpinBox::valueChanged, this, [this](int seconds)
    {
        if (diskIo->isRunning())
            {
                diskIo->start(seconds);
            }
    });
    connect(diskLog_checkbox, &QCheckBox::toggled, diskIo, &DiskIoMonitor::setLogEnabled);
    connect(diskIo, &DiskIoMonitor::started, this, [this]()
    {
        diskStatus_label->clear();
        diskStart_pushbutton->setText(tr("Stop"));
    });
    connect(diskIo, &DiskIoMonitor::stopped, this, [this](const QString &why)
    {
        diskStart_pushbutton->setText(tr("Start"));
        diskStatus_label->setText(why.isEmpty() ? QString() : tr("Stopped: %1").arg(why));
    });
    connect(diskIo, &DiskIoMonitor::layoutChanged, this, [this](const QString &rules)
    {
        diskResizePending = true;
        auto *holder = new QWidget();
        charts = new chartManager(holder);
        charts->setObjectName("diskCharts");
        charts->setjsonChartRuleObject(rules);
        charts->connectTracers();
        charts->setAllRanges(chartRange);
        charts->setisflow(chartFlow);
        charts->setMoveZoom(chartMoveZoom);
        diskCharts_scrollarea->setWidget(holder);
    });
    connect(diskIo, &DiskIoMonitor::newData, this, [this](const QString &headers, const QString &line)
    {
        if (charts)
            {
                charts->dataIncome(headers, line);
            }
    });
    //the widths once the rates are there, again for other disks (not every round: they jumped with the numbers)
    connect(diskIo, &DiskIoMonitor::updated, this, [this]()
    {
        if (diskResizePending && diskIo->model()->rowCount() > 0 && !diskIo->model()->index(0, 1).data().toString().isEmpty())
            {
                disk_tableview->resizeColumnsToContents();
                diskResizePending = false;
            }
        else if (!diskResizePending)
            {
                TableFit::widenToFit(disk_tableview);
            }
    });
    return page;
}

QWidget *FilesView::appsPage()
{
    appsRefresh_pushbutton = new QPushButton(tr("Refresh"));
    appsRefresh_pushbutton->setObjectName("appsRefreshButton");
    appsRefresh_pushbutton->setToolTip(tr("dumpsys diskstats: the sizes Android counted last (it counts them now and then, not at once)"));
    appsInstall_pushbutton = new QPushButton(QIcon::fromTheme("list-add"), tr("Install APK..."));
    appsInstall_pushbutton->setObjectName("appsInstallButton");
    appsInstall_pushbutton->setToolTip(tr("Install an APK from this computer (adb install; an installed app keeps its data).\n"
                                          "An APK dropped on the list is installed too"));
    appsRestore_pushbutton = new QPushButton(tr("Restore system app..."));
    appsRestore_pushbutton->setObjectName("appsRestoreButton");
    appsRestore_pushbutton->setToolTip(tr("A system app uninstalled for the phone's user back (cmd package install-existing)"));
    appsFilter_lineedit = new QLineEdit();
    appsFilter_lineedit->setObjectName("appsFilterEdit");
    appsFilter_lineedit->setPlaceholderText(tr("Filter: a part of the package"));
    appsFilter_lineedit->setClearButtonEnabled(true);
    appsStatus_label = new QLabel();
    appsStatus_label->setObjectName("appsStatusLabel");
    appsStatus_label->setWordWrap(true);
    appsStatus_label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    appsSummary_label = new QLabel();
    appsSummary_label->setObjectName("appsSummaryLabel");
    appsSummary_label->setWordWrap(true);
    apps_model = new QStandardItemModel(0, 0, this);
    apps_model->setHorizontalHeaderLabels({tr("Package"), tr("Type"), tr("App"), tr("Data"), tr("Cache"), tr("Total")});
    appsSort = new QSortFilterProxyModel(this);
    appsSort->setSourceModel(apps_model);
    appsSort->setSortRole(kSortRole);
    appsSort->setFilterKeyColumn(0);
    appsSort->setFilterCaseSensitivity(Qt::CaseInsensitive);
    apps_tableview = new QTableView();
    apps_tableview->setObjectName("appsTable");
    apps_tableview->setModel(appsSort);
    apps_tableview->setSortingEnabled(true);
    apps_tableview->sortByColumn(5, Qt::DescendingOrder);
    apps_tableview->setContextMenuPolicy(Qt::CustomContextMenu);
    apps_tableview->setAcceptDrops(true);
    apps_tableview->viewport()->setAcceptDrops(true);
    apps_tableview->viewport()->installEventFilter(this);
    setUpTable(apps_tableview);
    installer = new AppInstaller(this);
    auto *toolbar = new QHBoxLayout();
    toolbar->addWidget(appsRefresh_pushbutton);
    toolbar->addWidget(appsInstall_pushbutton);
    toolbar->addWidget(appsRestore_pushbutton);
    toolbar->addWidget(appsFilter_lineedit, 1);
    auto *page = new QWidget();
    auto *layout = new QVBoxLayout(page);
    layout->addLayout(toolbar);
    layout->addWidget(appsStatus_label);
    layout->addWidget(appsSummary_label);
    layout->addWidget(apps_tableview, 1);
    appsStatus_label->hide();
    connect(appsRefresh_pushbutton, &QPushButton::clicked, this, &FilesView::refreshApps);
    connect(appsInstall_pushbutton, &QPushButton::clicked, this, &FilesView::chooseApk);
    connect(appsRestore_pushbutton, &QPushButton::clicked, this, &FilesView::restoreSystemApp);
    connect(appsFilter_lineedit, &QLineEdit::textChanged, appsSort, &QSortFilterProxyModel::setFilterFixedString);
    connect(apps_tableview, &QTableView::customContextMenuRequested, this, &FilesView::appsMenu);
    connect(installer, &AppInstaller::finished, this, &FilesView::installFinished);
    return page;
}

void FilesView::refreshApps()
{
    appsStale = false;
    if (!usableDevice)
        {
            apps_model->setRowCount(0);
            appsSummary_label->clear();
            return;
        }
    const int number = ++appsRequest;
    appsRefresh_pushbutton->setEnabled(false);
    //the sizes, then which apps the user installed (one just installed is not in diskstats until Android counts again),
    //then all the installed ones (one uninstalled stays in diskstats until then)
    const QString packagesMarker = "__APM_PACKAGES__";
    const QString installedMarker = "__APM_ALL_PACKAGES__";
    adb->executeAsync("-s " + session->serial + " shell dumpsys diskstats; echo " + packagesMarker + "; " + AppActions::userPackagesCommand()
                          + "; echo " + installedMarker + "; " + AppActions::installedPackagesCommand(),
                      this, [this, number, packagesMarker, installedMarker](const QString &output)
    {
        if (number != appsRequest)
            {
                return;
            }
        appsRefresh_pushbutton->setEnabled(true);
        const int at = int(output.indexOf(packagesMarker));
        const int allAt = at < 0 ? -1 : int(output.indexOf(installedMarker, at));
        const QString diskstats = at < 0 ? output : output.left(at);
        const QSet<QString> userApps = at < 0 ? QSet<QString>()
                                              : AppActions::parsePackages(output.mid(at + packagesMarker.size(), allAt < 0 ? -1 : allAt - at - packagesMarker.size()));
        //no answer from pm: the list as diskstats tells it
        const QSet<QString> installed = allAt < 0 ? QSet<QString>() : AppActions::parsePackages(output.mid(allAt + installedMarker.size()));
        userPackages = userApps;
        packagesKnown = at >= 0;
        const FileSystem::AppStorage storage = FileSystem::parseAppStorage(diskstats);
        apps_model->setRowCount(0);
        bool hasData = false;
        QSet<QString> listed;
        const auto addApp = [&](const FileSystem::AppSize &app)
        {
            listed.insert(app.package);
            QStandardItem *type = textItem(at < 0 ? QString() : userApps.contains(app.package) ? tr("User") : tr("System"));
            apps_model->appendRow({textItem(app.package), type, sizeItem(double(app.app)), sizeItem(double(app.data)), sizeItem(double(app.cache)),
                                   sizeItem(app.app < 0 && app.data < 0 && app.cache < 0 ? -1.0 : double(app.total()))});
        };
        for (const FileSystem::AppSize &app : storage.apps)
            {
                if (!installed.isEmpty() && !installed.contains(app.package))
                    {
                        continue;
                    }
                hasData = hasData || app.data >= 0;
                addApp(app);
            }
        for (const QString &package : userApps)
            {
                if (!listed.contains(package))
                    {
                        FileSystem::AppSize app;
                        app.package = package;
                        addApp(app);
                    }
            }
        //Android 8 tells no data sizes
        apps_tableview->setColumnHidden(3, !hasData);
        QStringList summary;
        for (const auto &item : storage.summary)
            {
                summary << item.first + ": " + item.second;
            }
        appsSummary_label->setText(storage.apps.isEmpty() && summary.isEmpty() ? tr("No answer: %1").arg(diskstats.trimmed().left(200)) : summary.join(" • "));
        apps_tableview->resizeColumnsToContents();
    });
}

void FilesView::chooseApk()
{
    QSettings settings;
    const QString apk = QFileDialog::getOpenFileName(this, tr("Install an APK"), settings.value("apkFolder", QDir::homePath()).toString(),
                                                     tr("Android apps (*.apk)"));
    if (apk.isEmpty())
        {
            return;
        }
    settings.setValue("apkFolder", QFileInfo(apk).absolutePath());
    installApk(apk);
}

void FilesView::installApk(const QString &apk, bool allowDowngrade)
{
    appsStatus_label->show();
    if (!usableDevice || session->serial.isEmpty())
        {
            appsStatus_label->setText(tr("No device to install to"));
            return;
        }
    if (installer->isRunning())
        {
            appsStatus_label->setText(tr("Another APK is being installed: wait for it"));
            return;
        }
    appsInstall_pushbutton->setEnabled(false);
    appsStatus_label->setText(tr("Installing %1 on %2... (the phone may ask to confirm)").arg(QFileInfo(apk).fileName(), session->serial));
    installer->install(adb->binary(), session->serial, apk, allowDowngrade);
}

void FilesView::installFinished(const QString &apk, const AppActions::InstallResult &result)
{
    appsInstall_pushbutton->setEnabled(true);
    const QString name = QFileInfo(apk).fileName();
    if (result.ok)
        {
            appsStatus_label->setText(tr("Installed %1").arg(name));
            refreshApps();
            return;
        }
    appsStatus_label->setText(tr("%1 not installed: %2").arg(name, result.message));
    if (result.downgrade()
        && QMessageBox::question(this, tr("Install an older version"),
                                 tr("A newer version of this app is installed.\nInstall %1 over it anyway (adb install -d)?").arg(name),
                                 QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes)
        {
            installApk(apk, true);
        }
}

bool FilesView::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == apps_tableview->viewport() && (event->type() == QEvent::DragEnter || event->type() == QEvent::DragMove || event->type() == QEvent::Drop))
        {
            auto *drop = static_cast<QDropEvent *>(event);
            QString apk;
            if (drop->mimeData()->hasUrls() && drop->mimeData()->urls().size() == 1)
                {
                    const QString path = drop->mimeData()->urls().constFirst().toLocalFile();
                    if (path.endsWith(".apk", Qt::CaseInsensitive))
                        {
                            apk = path;
                        }
                }
            if (apk.isEmpty())
                {
                    event->ignore();
                    return true;
                }
            drop->acceptProposedAction();
            if (event->type() == QEvent::Drop)
                {
                    installApk(apk);
                }
            return true;
        }
    return QWidget::eventFilter(watched, event);
}

void FilesView::appsMenu(const QPoint &pos)
{
    const QModelIndex index = apps_tableview->indexAt(pos);
    if (!index.isValid())
        {
            return;
        }
    //names from the device go into its shell: only a package's form
    const QString package = ProcessActions::packageOf(appsSort->index(index.row(), 0).data().toString());
    if (package.isEmpty())
        {
            return;
        }
    const bool userApp = appsSort->index(index.row(), 1).data().toString() == tr("User");
    QMenu menu;
    menu.setToolTipsVisible(true);
    QAction *title = menu.addAction(package);
    title->setEnabled(false);
    menu.addSeparator();
    QAction *openFiles = menu.addAction(tr("Open files..."));
    openFiles->setToolTip(tr("The files its processes open and close (File activity; root, or a debuggable app)"));
    QAction *browseFiles = menu.addAction(tr("Browse its folder"));
    browseFiles->setToolTip(tr("/data/data/<package> in Browse (root, or a debuggable app)"));
    QAction *forceStop = menu.addAction(tr("Force-stop"));
    forceStop->setToolTip(tr("am force-stop: the app and all its processes end"));
    QAction *uninstall = menu.addAction(tr("Uninstall..."));
    uninstall->setToolTip(userApp ? tr("pm uninstall: the app and its data go")
                                  : tr("A part of the system: removed for the phone's user, it can be restored"));
    menu.addSeparator();
    QAction *copy = menu.addAction(tr("Copy package"));
    QAction *chosen = menu.exec(apps_tableview->viewport()->mapToGlobal(pos));
    if (!chosen)
        {
            return;
        }
    const QString serial = session->serial;
    if (chosen == openFiles)
        {
            monitorProcess(package, root_checkbox->isChecked());
        }
    else if (chosen == browseFiles)
        {
            browse("/data/data/" + package);
        }
    else if (chosen == copy)
        {
            QGuiApplication::clipboard()->setText(package);
        }
    else if (chosen == uninstall)
        {
            uninstallApp(package);
        }
    else if (chosen == forceStop)
        {
            appsStatus_label->show();
            appsStatus_label->setText(tr("Force-stopping %1...").arg(package));
            const QString command = ProcessActions::withExitCode(ProcessActions::forceStopCommand(package));
            adb->executeAsync("-s " + serial + " shell " + command, this, [this, package](const QString &output)
            {
                //no exit code: a timeout, adb not started, the device offline
                const ProcessActions::Outcome outcome = ProcessActions::interpret(output);
                const QString said = outcome.message.isEmpty() ? tr("no answer from the device") : outcome.message.right(300);
                appsStatus_label->setText(outcome.ok ? tr("Force-stopped %1").arg(package) : tr("%1 not force-stopped: %2").arg(package, said));
            }, 60000);
        }
}

void FilesView::uninstallApp(const QString &package)
{
    if (!usableDevice || ProcessActions::packageOf(package) != package)
        {
            return;
        }
    //not known as the user's (the list not read): asked as a part of the system, removed only for the user
    const bool systemApp = !packagesKnown || !userPackages.contains(package);
    const QString serial = session->serial;
    if (!confirmUninstall(this, package, serial, systemApp))
        {
            return;
        }
    appsStatus_label->show();
    appsStatus_label->setText(tr("Uninstalling %1...").arg(package));
    const QString command = systemApp ? AppActions::uninstallSystemCommand(package) : AppActions::uninstallCommand(package);
    adb->executeAsync("-s " + serial + " shell " + command, this, [this, package, systemApp](const QString &output)
    {
        const QString said = output.trimmed();
        if (said.startsWith("Success"))
            {
                appsStatus_label->setText(systemApp ? tr("Uninstalled %1 for the phone's user (Restore system app... brings it back)").arg(package)
                                                    : tr("Uninstalled %1").arg(package));
            }
        else
            {
                appsStatus_label->setText(tr("%1 not uninstalled: %2").arg(package, said.right(300)));
            }
        refreshApps();
    }, 60000);
}

void FilesView::restoreSystemApp()
{
    if (!usableDevice)
        {
            return;
        }
    const QString serial = session->serial;
    appsRestore_pushbutton->setEnabled(false);
    adb->executeAsync("-s " + serial + " shell " + AppActions::removedSystemPackagesCommand(), this, [this, serial](const QString &output)
    {
        appsRestore_pushbutton->setEnabled(true);
        if (serial != session->serial)
            {
                return;
            }
        const QStringList removed = AppActions::parseRemovedSystemPackages(output);
        appsStatus_label->show();
        if (removed.isEmpty())
            {
                appsStatus_label->setText(tr("No system app is uninstalled for the phone's user"));
                return;
            }
        bool ok = false;
        const QString package = QInputDialog::getItem(this, tr("Restore system app"), tr("Uninstalled for the phone's user:"), removed, 0, false, &ok);
        if (!ok || package.isEmpty() || serial != session->serial)
            {
                return;
            }
        appsStatus_label->setText(tr("Restoring %1...").arg(package));
        adb->executeAsync("-s " + serial + " shell " + AppActions::restoreCommand(package), this, [this, package](const QString &answer)
        {
            const QString said = answer.trimmed();
            //"Package com.example installed for user: 0"
            appsStatus_label->setText(said.contains("installed for user") ? tr("Restored %1").arg(package)
                                                                          : tr("%1 not restored: %2").arg(package, said.right(300)));
            refreshApps();
        }, 60000);
    });
}

void FilesView::readShownTab()
{
    if (!isVisible())
        {
            return;
        }
    if (tabs->currentIndex() == 1 && partitionsStale)
        {
            refreshPartitions();
        }
    else if (tabs->currentIndex() == 3 && appsStale)
        {
            refreshApps();
        }
}

void FilesView::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    readShownTab();
}

void FilesView::deviceChanged(bool usable)
{
    usableDevice = usable;
    partitionsStale = true;
    appsStale = true;
    //which apps are the user's is read again for this device
    packagesKnown = false;
    userPackages.clear();
    ++partitionsRequest;
    ++appsRequest;
    appsRefresh_pushbutton->setEnabled(true);
    //what was said of the device before; an install going on tells its end
    if (!installer->isRunning())
        {
            appsStatus_label->clear();
            appsStatus_label->hide();
        }
    activity->stop();
    diskIo->stop();
    browser->deviceChanged(usable);
    readShownTab();
}

void FilesView::setSessionFolder(const QString &folder)
{
    sessionFolder = folder;
    diskIo->setSessionFolder(folder);
}

void FilesView::setChartRange(int seconds)
{
    chartRange = seconds;
    if (charts)
        {
            charts->setAllRanges(seconds);
        }
}

void FilesView::setChartFlow(bool flow)
{
    chartFlow = flow;
    if (charts)
        {
            charts->setisflow(flow);
        }
}

void FilesView::setChartMoveZoom(bool on)
{
    chartMoveZoom = on;
    if (charts)
        {
            charts->setMoveZoom(on);
        }
}
