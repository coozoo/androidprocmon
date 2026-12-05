/* Author: Yuriy Kuzin
 */
#include "savedtoast.h"
#include "topmonitorview.h"

#include <QGridLayout>
#include <QHeaderView>
#include <QScrollBar>
#include <QSettings>
#include <QTextStream>
#include <QTimer>

TopMonitorView::TopMonitorView(AdbClient *adbClient, const DeviceSession *deviceSession, QWidget *parent) : QGroupBox(parent)
{
    monitor = new TopMonitor(adbClient, deviceSession, this);

    //process Top section
    //clear table with logged top data
    processTopStatClear_toolbutton = new QToolButton();
    processTopStatClear_toolbutton->setObjectName("topClearButton");
    processTopStatClear_toolbutton->setToolTip(tr("Clear"));
    processTopStatClear_toolbutton->setIcon(QIcon(QPixmap(":/images/remove.png")));
    //start stop top to perform monitoring of memory and cpu
    processTopStatStartStop_pushbutton = new QPushButton();
    processTopStatStartStop_pushbutton->setObjectName("topStartStopButton");
    processTopStatStartStop_pushbutton->setText(tr("Start"));
    //process name to monitor
    processTopStatFilter_lineedit = new QLineEdit();
    processTopStatFilter_lineedit->setObjectName("topFilterEdit");
    processTopStatFilter_lineedit->setPlaceholderText(tr("Enter part of app name; several: a, b"));
    processTopStatFilter_lineedit->setToolTip(tr("The end of the process name; several processes separated by commas"));
    chartProcess_combobox = new QComboBox();
    chartProcess_combobox->setObjectName("topChartProcessCombo");
    chartProcess_combobox->setToolTip(tr("The process the charts show (the table and the csv files have all of them)"));
    chartProcess_combobox->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    chartProcess_combobox->setVisible(false);
    //checkbox to enable disable csv file writing
    processTopStatEnableLog_checkbox = new QCheckBox();
    processTopStatEnableLog_checkbox->setObjectName("topLogCheck");
    processTopStatEnableLog_checkbox->setChecked(true);
    processTopStatEnableLog_checkbox->setText(tr("Log"));
    processTopStatEnableLog_checkbox->setToolTip(tr("Enable/disable writing to file"));
    processTopStatNormalise_checkbox = new QCheckBox(tr("100% = device"));
    processTopStatNormalise_checkbox->setObjectName("topNormaliseCheck");
    processTopStatNormalise_checkbox->setToolTip(tr("Charts: CPU as a part of the whole device.\n"
                                                    "Toybox top counts every core as 100% (\"800%cpu\" on 8 cores);\n"
                                                    "ticked, its CPU values are divided by the number of cores.\n"
                                                    "The table and the csv keep top's own values."));
    processTopStatNormalise_checkbox->setChecked(QSettings().value("topMonitor/normalise", false).toBool());
    monitor->setNormalised(processTopStatNormalise_checkbox->isChecked());
    //where the csv files go
    processTopStatOpenFolder_toolbutton = new QToolButton();
    processTopStatOpenFolder_toolbutton->setObjectName("topOpenFolderButton");
    processTopStatOpenFolder_toolbutton->setIcon(QIcon::fromTheme("folder-open", style()->standardIcon(QStyle::SP_DirOpenIcon)));
    processTopStatOpenFolder_toolbutton->setToolTip(tr("Open the folder of the csv files"));
    //table for data captured from top
    processTopStat_tableview = new QTableView();
    processTopStat_tableview->setObjectName("topTable");
    processTopStat_tableview->verticalHeader()->setDefaultSectionSize(20);
    processTopStat_tableview->setSelectionBehavior(QAbstractItemView::SelectRows);
    processTopStat_tableview->setEditTriggers(QAbstractItemView::NoEditTriggers);
    processTopStatSort = new QSortFilterProxyModel(this);
    processTopStatSort->setSourceModel(monitor->model());
    processTopStat_tableview->setModel(processTopStatSort);
    //unsorted (the rows as they came) until a header is clicked
    processTopStat_tableview->horizontalHeader()->setSortIndicator(-1, Qt::AscendingOrder);
    processTopStat_tableview->setSortingEnabled(true);
    //lineedit to show top errors
    processTopStatStatus_lineedit = new QLineEdit();
    processTopStatStatus_lineedit->setVisible(false);
    //spinbox to set timeout how often data returned default 5
    processTopStatTimeout_spinbox = new QSpinBox();
    processTopStatTimeout_spinbox->setObjectName("topIntervalSpin");
    processTopStatTimeout_spinbox->setMinimum(2);
    processTopStatTimeout_spinbox->setValue(5);
    processTopStatTimeout_spinbox->setToolTip(tr("Timeout"));
    //make top table little bit more user friendly :)
    processTopStat_tableview->horizontalHeader()->setSectionsMovable(true);
    processTopStat_tableview->horizontalHeader()->setDragEnabled(true);
    processTopStat_tableview->horizontalHeader()->setDragDropMode(QAbstractItemView::InternalMove);

    //top results section composing
    QGridLayout *processTopStat_gridlayout = new QGridLayout();
    setLayout(processTopStat_gridlayout);
    processTopStat_gridlayout->addWidget(processTopStatFilter_lineedit, 0, 0);
    processTopStat_gridlayout->addWidget(chartProcess_combobox, 0, 1);
    processTopStat_gridlayout->addWidget(processTopStatTimeout_spinbox, 0, 2);
    processTopStat_gridlayout->addWidget(processTopStatStartStop_pushbutton, 0, 3);
    processTopStat_gridlayout->addWidget(processTopStatEnableLog_checkbox, 0, 4);
    processTopStat_gridlayout->addWidget(processTopStatNormalise_checkbox, 0, 5);
    processTopStat_gridlayout->addWidget(processTopStatOpenFolder_toolbutton, 0, 6);
    processTopStat_gridlayout->addWidget(processTopStatClear_toolbutton, 0, 7);
    processTopStat_gridlayout->addWidget(processTopStat_tableview, 1, 0, 1, 8);
    processTopStat_gridlayout->addWidget(processTopStatStatus_lineedit, 2, 0, 1, 8);

    //clear top table button clicked
    connect(processTopStatClear_toolbutton, &QToolButton::clicked, this, &TopMonitorView::clearProcessTopStat);
    //stopstart monitor button clicked
    connect(processTopStatStartStop_pushbutton, &QPushButton::clicked, this, &TopMonitorView::on_processTopStatStartStop_pushbutton_clicked);
    connect(processTopStatOpenFolder_toolbutton, &QToolButton::clicked, this, [this]()
    {
        notify::openFolder(this, {monitor->logFolder(), AppPaths::statsDir()});
    });
    connect(processTopStatEnableLog_checkbox, &QCheckBox::toggled, monitor, &TopMonitor::setLogEnabled);
    connect(processTopStatNormalise_checkbox, &QCheckBox::toggled, this, [this](bool on)
    {
        QSettings().setValue("topMonitor/normalise", on);
        monitor->setNormalised(on);
    });
    connect(monitor, &TopMonitor::headersReady, processTopStat_tableview, &QTableView::resizeColumnsToContents);
    connect(monitor, &TopMonitor::started, this, &TopMonitorView::on_started);
    connect(monitor, &TopMonitor::stopped, this, &TopMonitorView::on_processTopStat_closed);
    connect(monitor, &TopMonitor::rowAdded, this, &TopMonitorView::on_rowAdded);
    connect(chartProcess_combobox, &QComboBox::currentTextChanged, this, [this](const QString &name)
    {
        if (!name.isEmpty() && name != monitor->chartProcess())
            {
                monitor->setChartProcess(name);
                emit chartProcessChanged();
            }
    });
}

void TopMonitorView::updateChartProcesses()
{
    const QStringList names = monitor->processes();
    const QSignalBlocker blocker(chartProcess_combobox);
    chartProcess_combobox->clear();
    chartProcess_combobox->addItems(names);
    chartProcess_combobox->setCurrentText(monitor->chartProcess());
    chartProcess_combobox->setVisible(names.size() > 1);
}

//slot on start stop top button
void TopMonitorView::on_processTopStatStartStop_pushbutton_clicked()
{
    if (!monitor->isRunning())
        {
            monitor->start(processTopStatFilter_lineedit->text(), processTopStatTimeout_spinbox->text());
        }
    else
        {
            monitor->stop();
        }
}

void TopMonitorView::monitorProcess(const QString &name)
{
    if (!monitor->isRunning())
        {
            processTopStatFilter_lineedit->setText(name);
            processTopStatStartStop_pushbutton->click();
            return;
        }
    if (monitor->processes().contains(name) || !restartWith.isEmpty())
        {
            return;
        }
    //one more: top is started again with it (its command has the names in it)
    restartWith = (monitor->processes() << name).join(", ");
    monitor->stop();
}

//stop and clear top table
void TopMonitorView::clearProcessTopStat()
{
    if (monitor->isRunning())
        {
            monitor->stop();
        }
    processTopStat_tableview->clearSelection();
    monitor->clearModel();
}

void TopMonitorView::on_started()
{
    processTopStatFilter_lineedit->setEnabled(false);
    processTopStatTimeout_spinbox->setEnabled(false);
    processTopStatStartStop_pushbutton->setText(tr("Stop"));
    updateChartProcesses();
    emit runningChanged(true);
}

//slot on top process closed
void TopMonitorView::on_processTopStat_closed(int reason)
{
    processTopStatFilter_lineedit->setEnabled(true);
    processTopStatTimeout_spinbox->setEnabled(true);
    processTopStatStatus_lineedit->setText("Adb closed " + QString::number(reason));
    processTopStatStartStop_pushbutton->setText(tr("Start"));
    emit runningChanged(false);
    if (!restartWith.isEmpty())
        {
            processTopStatFilter_lineedit->setText(restartWith);
            restartWith.clear();
            //once this stop is through (the process is closed now)
            QTimer::singleShot(0, this, [this]()
            {
                if (!monitor->isRunning())
                    {
                        processTopStatStartStop_pushbutton->click();
                    }
            });
        }
}

void TopMonitorView::on_rowAdded()
{
    //the widths from the first rows (on every row it measured up to a thousand rows each time)
    if (monitor->model()->rowCount() < 3)
        {
            processTopStat_tableview->resizeColumnsToContents();
        }
    //scrolltable on new row if it's bottom position
    if (processTopStat_tableview->verticalScrollBar()->value() == processTopStat_tableview->verticalScrollBar()->maximum())
        {
            processTopStat_tableview->scrollToBottom();
        }
}
