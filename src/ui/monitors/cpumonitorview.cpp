/* Author: Yuriy Kuzin
 */
#include "cpumonitorview.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QSettings>
#include <QSplitter>
#include <QVBoxLayout>
#include "loadbardelegate.h"
#include "tablefit.h"
#include "savedtoast.h"

namespace {
const char kIntervalSetting[] = "cpuMonitor/interval";
const int kLoadColumn = 2;

void setUpTable(QTableView *table)
{
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(20);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->horizontalHeader()->setStretchLastSection(true);
}
}

CpuMonitorView::CpuMonitorView(AdbClient *adbClient, const DeviceSession *deviceSession, QWidget *parent) : QWidget(parent)
{
    monitor = new CpuMonitor(adbClient, deviceSession, this);

    startStop_pushbutton = new QPushButton(tr("Start"));
    startStop_pushbutton->setObjectName("cpuStartStopButton");
    startStop_pushbutton->setToolTip(tr("Read the load, frequency and temperatures of the device's CPU"));
    interval_spinbox = new QSpinBox();
    interval_spinbox->setObjectName("cpuIntervalSpin");
    interval_spinbox->setRange(1, 60);
    interval_spinbox->setSuffix(tr(" s"));
    interval_spinbox->setToolTip(tr("How often"));
    interval_spinbox->setValue(QSettings().value(kIntervalSetting, 2).toInt());
    log_checkbox = new QCheckBox(tr("Log"));
    log_checkbox->setObjectName("cpuLogCheck");
    log_checkbox->setChecked(true);
    log_checkbox->setToolTip(tr("Write cpu.csv into this run's data folder"));
    openFolder_toolbutton = new QToolButton();
    openFolder_toolbutton->setObjectName("cpuOpenFolderButton");
    openFolder_toolbutton->setIcon(QIcon::fromTheme("folder-open", style()->standardIcon(QStyle::SP_DirOpenIcon)));
    openFolder_toolbutton->setToolTip(tr("Open the folder of the csv files"));
    status_label = new QLabel();
    status_label->setObjectName("cpuStatusLabel");
    status_label->setStyleSheet("QLabel { color: #a04000; }");

    cores_tableview = new QTableView();
    cores_tableview->setObjectName("cpuCoresTable");
    cores_tableview->setModel(monitor->model());
    cores_tableview->setItemDelegateForColumn(kLoadColumn, new LoadBarDelegate(cores_tableview));
    setUpTable(cores_tableview);
    thermal_tableview = new QTableView();
    thermal_tableview->setObjectName("cpuThermalTable");
    thermal_tableview->setModel(monitor->thermalModel());
    setUpTable(thermal_tableview);
    thermal_label = new QLabel(tr("Temperatures: none readable (most devices need root for them)"));
    thermal_label->setObjectName("cpuThermalLabel");
    thermal_label->setWordWrap(true);
    thermal_label->setVisible(false);
    auto *thermal = new QWidget();
    auto *thermalLayout = new QVBoxLayout(thermal);
    thermalLayout->setContentsMargins(0, 0, 0, 0);
    thermalLayout->addWidget(thermal_tableview);
    thermalLayout->addWidget(thermal_label);

    charts_scrollarea = new QScrollArea();
    charts_scrollarea->setObjectName("cpuChartsArea");
    charts_scrollarea->setWidgetResizable(true);

    auto *toolbar = new QHBoxLayout();
    toolbar->addWidget(startStop_pushbutton);
    toolbar->addWidget(interval_spinbox);
    toolbar->addWidget(log_checkbox);
    toolbar->addWidget(openFolder_toolbutton);
    toolbar->addWidget(status_label, 1);
    auto *tables = new QSplitter(Qt::Horizontal);
    tables->addWidget(cores_tableview);
    tables->addWidget(thermal);
    tables->setStretchFactor(0, 3);
    tables->setStretchFactor(1, 1);
    auto *top = new QWidget();
    auto *topLayout = new QVBoxLayout(top);
    topLayout->setContentsMargins(0, 0, 0, 0);
    topLayout->addLayout(toolbar);
    //the tables take the height, the toolbar stays one row
    topLayout->addWidget(tables, 1);
    auto *splitter = new QSplitter(Qt::Vertical);
    splitter->addWidget(top);
    splitter->addWidget(charts_scrollarea);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 3);
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(splitter);

    connect(startStop_pushbutton, &QPushButton::clicked, this, &CpuMonitorView::startStop);
    connect(interval_spinbox, &QSpinBox::valueChanged, this, [this](int seconds)
    {
        QSettings().setValue(kIntervalSetting, seconds);
        if (monitor->isRunning())
            {
                monitor->start(seconds);
            }
    });
    connect(log_checkbox, &QCheckBox::toggled, monitor, &CpuMonitor::setLogEnabled);
    connect(openFolder_toolbutton, &QToolButton::clicked, this, [this]()
    {
        notify::openFolder(this, {monitor->logFolder(), AppPaths::statsDir()});
    });
    connect(monitor, &CpuMonitor::started, this, [this]()
    {
        status_label->clear();
        startStop_pushbutton->setText(tr("Stop"));
        emit runningChanged(true);
    });
    connect(monitor, &CpuMonitor::stopped, this, [this](const QString &why)
    {
        status_label->setText(why.isEmpty() ? QString() : tr("Stopped: %1").arg(why));
        startStop_pushbutton->setText(tr("Start"));
        emit runningChanged(false);
    });
    connect(monitor, &CpuMonitor::layoutChanged, this, &CpuMonitorView::makeCharts);
    connect(monitor, &CpuMonitor::newData, this, [this](const QString &headers, const QString &line)
    {
        if (cpuCharts)
            {
                cpuCharts->dataIncome(headers, line);
            }
    });
    connect(monitor, &CpuMonitor::updated, this, [this]()
    {
        thermal_label->setVisible(monitor->thermalModel()->rowCount() == 0);
        thermal_tableview->setVisible(monitor->thermalModel()->rowCount() > 0);
        //the widths once the loads are there, then wider only when a value needs it (442 MHz, later 1586)
        if (resizePending && !monitor->model()->index(0, kLoadColumn).data().toString().isEmpty())
            {
                cores_tableview->resizeColumnsToContents();
                resizePending = false;
            }
        else if (!resizePending)
            {
                TableFit::widenToFit(cores_tableview);
            }
    });
}

void CpuMonitorView::startStop()
{
    if (monitor->isRunning())
        {
            monitor->stop();
        }
    else
        {
            monitor->start(interval_spinbox->value());
        }
}

void CpuMonitorView::setChartRange(int seconds)
{
    chartRange = seconds;
    if (cpuCharts)
        {
            cpuCharts->setAllRanges(seconds);
        }
}

void CpuMonitorView::setChartFlow(bool flow)
{
    chartFlow = flow;
    if (cpuCharts)
        {
            cpuCharts->setisflow(flow);
        }
}

void CpuMonitorView::setChartMoveZoom(bool on)
{
    chartMoveZoom = on;
    if (cpuCharts)
        {
            cpuCharts->setMoveZoom(on);
        }
}

void CpuMonitorView::makeCharts(const QString &rules)
{
    resizePending = true;
    //the charts of the other cores go with their holder
    auto *holder = new QWidget();
    cpuCharts = new chartManager(holder);
    cpuCharts->setObjectName("cpuCharts");
    cpuCharts->setjsonChartRuleObject(rules);
    cpuCharts->connectTracers();
    cpuCharts->setAllRanges(chartRange);
    cpuCharts->setisflow(chartFlow);
    cpuCharts->setMoveZoom(chartMoveZoom);
    charts_scrollarea->setWidget(holder);
}
