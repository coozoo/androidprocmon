/* Author: Yuriy Kuzin
 */
#include "savedtoast.h"
#include "apmlog.h"
#include "dumpsysmonitorview.h"

#include <QGridLayout>
#include <QHeaderView>
#include <QScrollBar>

DumpsysMonitorView::DumpsysMonitorView(AdbClient *adbClient, const DeviceSession *deviceSession, QWidget *parent) : QGroupBox(parent)
{
    monitor = new DumpsysMonitor(adbClient, deviceSession, this);

    //dumpsys section
    //clear table with dumpsys logged data
    processDumpsysStatClear_toolbutton = new QToolButton();
    processDumpsysStatClear_toolbutton->setObjectName("dumpsysClearButton");
    processDumpsysStatClear_toolbutton->setToolTip(tr("Clear"));
    processDumpsysStatClear_toolbutton->setIcon(QIcon(QPixmap(":/images/remove.png")));
    //start stop dumpsys logging
    processDumpsysStatStartStop_pushbutton = new QPushButton();
    processDumpsysStatStartStop_pushbutton->setObjectName("dumpsysStartStopButton");
    processDumpsysStatStartStop_pushbutton->setText(tr("Start"));
    //field for application name to monitor
    processDumpsysStatFilter_lineedit = new QLineEdit();
    processDumpsysStatFilter_lineedit->setObjectName("dumpsysFilterEdit");
    processDumpsysStatFilter_lineedit->setPlaceholderText(tr("Enter app name"));
    //checkbox to enable disable csv file logging
    processDumpsysStatEnableLog_checkbox = new QCheckBox();
    processDumpsysStatEnableLog_checkbox->setObjectName("dumpsysLogCheck");
    processDumpsysStatEnableLog_checkbox->setChecked(true);
    processDumpsysStatEnableLog_checkbox->setText(tr("Log"));
    processDumpsysStatEnableLog_checkbox->setToolTip(tr("Enable/disable writing to file"));
    //where the csv files go
    processDumpsysStatOpenFolder_toolbutton = new QToolButton();
    processDumpsysStatOpenFolder_toolbutton->setObjectName("dumpsysOpenFolderButton");
    processDumpsysStatOpenFolder_toolbutton->setIcon(QIcon::fromTheme("folder-open", style()->standardIcon(QStyle::SP_DirOpenIcon)));
    processDumpsysStatOpenFolder_toolbutton->setToolTip(tr("Open the folder of the csv files"));
    //table for dumpsyss data
    processDumpsysStat_tableview = new QTableView();
    processDumpsysStat_tableview->setObjectName("dumpsysTable");
    processDumpsysStat_tableview->verticalHeader()->setDefaultSectionSize(20);
    processDumpsysStat_tableview->setSelectionBehavior(QAbstractItemView::SelectRows);
    processDumpsysStat_tableview->setEditTriggers(QAbstractItemView::NoEditTriggers);
    processDumpsysStatSort = new QSortFilterProxyModel(this);
    processDumpsysStatSort->setSourceModel(monitor->model());
    processDumpsysStat_tableview->setModel(processDumpsysStatSort);
    //unsorted (the rows as they came) until a header is clicked
    processDumpsysStat_tableview->horizontalHeader()->setSortIndicator(-1, Qt::AscendingOrder);
    processDumpsysStat_tableview->setSortingEnabled(true);
    //lineedit to show errors of dumpsys section
    processDumpsysStatStatus_lineedit = new QLineEdit();
    processDumpsysStatStatus_lineedit->setVisible(false);
    //spinbox to set timeout how often data returned default 5
    processDumpsysStatTimeout_spinbox = new QSpinBox();
    processDumpsysStatTimeout_spinbox->setObjectName("dumpsysIntervalSpin");
    processDumpsysStatTimeout_spinbox->setMinimum(2);
    processDumpsysStatTimeout_spinbox->setValue(5);
    processDumpsysStatTimeout_spinbox->setToolTip(tr("Timeout"));
    //make dumpsys table more user friendly
    processDumpsysStat_tableview->horizontalHeader()->setSectionsMovable(true);
    processDumpsysStat_tableview->horizontalHeader()->setDragEnabled(true);
    processDumpsysStat_tableview->horizontalHeader()->setDragDropMode(QAbstractItemView::InternalMove);

    //dumpsys presults section composing
    QGridLayout *processDumpsysStat_gridlayout = new QGridLayout();
    setLayout(processDumpsysStat_gridlayout);
    processDumpsysStat_gridlayout->addWidget(processDumpsysStatFilter_lineedit, 0, 0);
    processDumpsysStat_gridlayout->addWidget(processDumpsysStatTimeout_spinbox, 0, 1);
    processDumpsysStat_gridlayout->addWidget(processDumpsysStatStartStop_pushbutton, 0, 2);
    processDumpsysStat_gridlayout->addWidget(processDumpsysStatEnableLog_checkbox, 0, 3);
    processDumpsysStat_gridlayout->addWidget(processDumpsysStatOpenFolder_toolbutton, 0, 4);
    processDumpsysStat_gridlayout->addWidget(processDumpsysStatClear_toolbutton, 0, 5);
    processDumpsysStat_gridlayout->addWidget(processDumpsysStat_tableview, 1, 0, 1, 6);
    processDumpsysStat_gridlayout->addWidget(processDumpsysStatStatus_lineedit, 2, 0, 1, 6);

    //clear dumpsys button clicked
    connect(processDumpsysStatClear_toolbutton, &QToolButton::clicked, this, &DumpsysMonitorView::clearProcessDumpsysStat);
    //start stop dumpsys monitor
    connect(processDumpsysStatStartStop_pushbutton, &QPushButton::clicked, this, &DumpsysMonitorView::on_processDumpsysStatStartStop_pushbutton_clicked);
    connect(processDumpsysStatOpenFolder_toolbutton, &QToolButton::clicked, this, [this]()
    {
        notify::openFolder(this, {monitor->logFolder(), AppPaths::statsDir()});
    });
    connect(processDumpsysStatEnableLog_checkbox, &QCheckBox::toggled, monitor, &DumpsysMonitor::setLogEnabled);
    connect(monitor, &DumpsysMonitor::started, this, &DumpsysMonitorView::on_dumpsysProcStarted);
    connect(monitor, &DumpsysMonitor::stopped, this, &DumpsysMonitorView::on_dumpsysProcStopped);
    connect(monitor, &DumpsysMonitor::rowAdded, this, &DumpsysMonitorView::on_rowAdded);
}

/* Slot on button dumpsys stop start clicked */
void DumpsysMonitorView::on_processDumpsysStatStartStop_pushbutton_clicked()
{
    monitor->startStop(processDumpsysStatFilter_lineedit->text(), processDumpsysStatTimeout_spinbox->value());
}

void DumpsysMonitorView::monitorProcess(const QString &name)
{
    if (!monitor->isRunning())
        {
            processDumpsysStatFilter_lineedit->setText(name);
            processDumpsysStatStartStop_pushbutton->click();
        }
    else
        {
            qCDebug(lcUi).noquote() << "another dumpsys already launched";
        }
}

//Function to clear dumpsys table
void DumpsysMonitorView::clearProcessDumpsysStat()
{
    processDumpsysStat_tableview->clearSelection();
    monitor->clearModel();
}

/* slot on dumpsys timer started */
void DumpsysMonitorView::on_dumpsysProcStarted()
{
    processDumpsysStatStartStop_pushbutton->setText(tr("Stop"));
    emit runningChanged(true);
    processDumpsysStatFilter_lineedit->setEnabled(false);
    processDumpsysStatTimeout_spinbox->setEnabled(false);
}

/* slot on dumpsys timer stopped */
void DumpsysMonitorView::on_dumpsysProcStopped()
{
    processDumpsysStatStartStop_pushbutton->setText(tr("Start"));
    emit runningChanged(false);
    processDumpsysStatFilter_lineedit->setEnabled(true);
    processDumpsysStatTimeout_spinbox->setEnabled(true);
}

void DumpsysMonitorView::on_rowAdded()
{
    if (monitor->model()->rowCount() < 3)
        {
            processDumpsysStat_tableview->resizeColumnsToContents();
        }
    if (processDumpsysStat_tableview->verticalScrollBar()->value() == processDumpsysStat_tableview->verticalScrollBar()->maximum())
        {
            processDumpsysStat_tableview->scrollToBottom();
        }
}
