/* Author: Yuriy Kuzin
 */
#include "maincontainer.h"
#include "apmlog.h"
#include "maincontainerform.h"
#include "chartrulesfile.h"
#include "savedtoast.h"
#include <QTimer>


mainContainer::mainContainer(QWidget *parent) : QWidget(parent), ui(new Ui::mainContainerForm)
{
    ui->setupUi(this);
    //set datetime stamp for filename
    datetimefile = QDateTime::fromMSecsSinceEpoch(QDateTime::currentMSecsSinceEpoch()).toString("dd.MM.yyyy_hh.mm.ss.zzz");

    //rules for charts: built in, or the user's force_chart_rules.json
    const QString configpath = AppPaths::configDir();
    QDir().mkpath(configpath);
    const QString migrated = ChartRulesFile::migrate(configpath, ":/chart_rules.json");
    if (!migrated.isEmpty())
        {
            qCInfo(lcChart) << "chart rules:" << migrated;
        }
    const ChartRulesFile::Rules rules = ChartRulesFile::load(configpath, ":/chart_rules.json");
    if (!rules.warning.isEmpty())
        {
            qCWarning(lcChart).noquote() << rules.warning;
            chartRulesWarning = rules.warning;
        }
    const QString jsonTopRuleStr = rules.top;
    const QString jsonDumpsysRuleStr = rules.dumpsys;

    //create adbviewer object
    adbViewer_cont = new adbViewer(ui->adbviewer_groupBox);
    adbViewer_cont->setstrDateTimeFile(datetimefile);
    ui->adbviewer_groupBox->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    //create charts manger for top table and connect data slot to signal from adbviwer
    chartsTop = new chartManager(ui->charts_scrollArea->widget());
    chartsTop->setObjectName("topCharts");
    chartsTop->setstrDateTimeFile(datetimefile);
    chartsTop->setjsonChartRuleObject(jsonTopRuleStr);
    chartsTop->connectTracers();
    connect(adbViewer_cont, &adbViewer::processTopStatNewData, chartsTop, &chartManager::dataIncome);
    //several processes in the top monitor: the charts start again with the one chosen
    connect(adbViewer_cont->topMonitorView, &TopMonitorView::chartProcessChanged, chartsTop, &chartManager::resetAllCharts);
    //create chart manager for dumpsys table and connect data slot to signal from adbviwer
    chartsDumpsys = new chartManager(ui->chartsDumpsys_scrollArea->widget());
    chartsDumpsys->setObjectName("dumpsysCharts");
    chartsDumpsys->setstrDateTimeFile(datetimefile);
    chartsDumpsys->setjsonChartRuleObject(jsonDumpsysRuleStr);
    chartsDumpsys->connectTracers();
    connect(adbViewer_cont, &adbViewer::processDumpsysStatNewData, chartsDumpsys, &chartManager::dataIncome);
    //the CPU monitor: a tab with its table and charts (made for the device's cores)
    CpuMonitorView *cpuView = adbViewer_cont->cpuMonitorView;
    ui->adbviewer_tabWidget->addTab(cpuView, tr("CPU"));
    ui->adbviewer_tabWidget->addTab(adbViewer_cont->systemInfoView, tr("Device"));
    FilesView *filesView = adbViewer_cont->filesView;
    ui->adbviewer_tabWidget->addTab(filesView, tr("Files"));
    //"Open files..." in the process list: that process in the Files tab
    connect(adbViewer_cont->processListView, &ProcessListView::openFilesRequested, this, [this, filesView](const QString &name)
    {
        ui->adbviewer_tabWidget->setCurrentWidget(filesView);
        filesView->monitorProcess(name, adbViewer_cont->processListView->actionsAsRoot());
    });

    //QAction* resetAllCharts_toolbutton = new QAction("Reset All Charts",ui->toolbar);
    //resetAllCharts_toolbutton->setToolTip("Reset All Charts");

    //create toolbar and fill with buttons
    resetAllCharts_toolbutton = new QToolButton;
    resetAllCharts_toolbutton->setIcon(QIcon(QPixmap(":/images/error.png")));
    resetAllCharts_toolbutton->setToolTip(tr("Reset All Charts"));
    ui->toolbar->addWidget(resetAllCharts_toolbutton);
    fitAllCharts_toolbutton = new QToolButton;
    fitAllCharts_toolbutton->setObjectName("fitChartsButton");
    fitAllCharts_toolbutton->setIcon(QIcon::fromTheme("zoom-fit-best", QIcon(QPixmap(":/images/refresh.png"))));
    fitAllCharts_toolbutton->setToolTip(tr("Fit all charts and follow new data again\n(a double-click fits one chart)"));
    ui->toolbar->addWidget(fitAllCharts_toolbutton);
    moveZoom_toolbutton = new QToolButton();
    moveZoom_toolbutton->setObjectName("moveZoomButton");
    moveZoom_toolbutton->setIcon(QIcon(QPixmap(":/images/move.png")));
    moveZoom_toolbutton->setCheckable(true);
    moveZoom_toolbutton->setToolTip(tr("Move/zoom charts\nOn: dragging a chart moves it, the mouse wheel zooms it\nOff: the charts stay put and the wheel scrolls the charts' page"));
    ui->toolbar->addWidget(moveZoom_toolbutton);
    ui->toolbar->addSeparator();
    showhideTop = new QToolButton;
    showhideTop->setIcon(QIcon(QPixmap(":/images/remove.png")));
    showhideTop->setToolTip(tr("Hide Top"));
    showhideTop->setCheckable(true);
    ui->toolbar->addWidget(showhideTop);
    showhideDump = new QToolButton;
    showhideDump->setIcon(QIcon(QPixmap(":/images/remove.png")));
    showhideDump->setToolTip(tr("Hide Dumpsys"));
    showhideDump->setCheckable(true);
    ui->toolbar->addWidget(showhideDump);
    ui->toolbar->addSeparator();
    range_lable = new QLabel();
    range_lable->setText(tr("Range(min): "));
    ui->toolbar->addWidget(range_lable);
    range_spinbox = new QSpinBox();
    range_spinbox->setMinimum(1);
    range_spinbox->setMaximum(100000);
    range_spinbox->setAlignment(Qt::AlignRight);
    range_spinbox->setValue(10);
    ui->toolbar->addWidget(range_spinbox);
    flow_checkbox = new QCheckBox();
    flow_checkbox->setText(tr("Flow"));
    flow_checkbox->setToolTip(tr("After this time data on chart will move out so it will look like a flow"));
    ui->toolbar->addWidget(flow_checkbox);
    ui->toolbar->addSeparator();
    savechartimages_toolbutton = new QToolButton();
    savechartimages_toolbutton->setIcon(QIcon(QPixmap(":/images/disc-floopy.png")));
    savechartimages_toolbutton->setToolTip(tr("Save all charts as png images to the log folder"));
    ui->toolbar->addWidget(savechartimages_toolbutton);
    imageformat_combobox = new QComboBox();
    imageformat_combobox->setToolTip(tr("Choose output format"));
    imageformat_combobox->addItem("png");
    imageformat_combobox->addItem("jpg");
    ui->toolbar->addWidget(imageformat_combobox);
    imagewidth_spinbox = new QSpinBox();
    imagewidth_spinbox->setToolTip(tr("Set image width"));
    imagewidth_spinbox->setMinimum(0);
    imagewidth_spinbox->setMaximum(5000);
    imagewidth_spinbox->setAlignment(Qt::AlignRight);
    imagewidth_spinbox->setValue(1366);
    ui->toolbar->addWidget(imagewidth_spinbox);
    imageheight_spinbox = new QSpinBox();
    imageheight_spinbox->setToolTip(tr("Set image height"));
    imageheight_spinbox->setMinimum(0);
    imageheight_spinbox->setMaximum(5000);
    imageheight_spinbox->setAlignment(Qt::AlignRight);
    imageheight_spinbox->setValue(768);
    ui->toolbar->addWidget(imageheight_spinbox);
    openDataFolder_toolbutton = new QToolButton();
    openDataFolder_toolbutton->setObjectName("openDataFolderButton");
    openDataFolder_toolbutton->setIcon(QIcon::fromTheme("folder-open", style()->standardIcon(QStyle::SP_DirOpenIcon)));
    openDataFolder_toolbutton->setToolTip(tr("Open the folder of this run's csv files and saved charts"));
    ui->toolbar->addWidget(openDataFolder_toolbutton);


    //make connection for each toolbar element
    connect(resetAllCharts_toolbutton, &QToolButton::clicked, chartsTop, &chartManager::resetAllCharts);
    connect(resetAllCharts_toolbutton, &QToolButton::clicked, chartsDumpsys, &chartManager::resetAllCharts);
    connect(fitAllCharts_toolbutton, &QToolButton::clicked, chartsTop, &chartManager::fitAllCharts);
    connect(fitAllCharts_toolbutton, &QToolButton::clicked, chartsDumpsys, &chartManager::fitAllCharts);
    connect(resetAllCharts_toolbutton, &QToolButton::clicked, this, [cpuView]()
    {
        if (cpuView->charts())
            {
                cpuView->charts()->resetAllCharts();
            }
    });
    connect(fitAllCharts_toolbutton, &QToolButton::clicked, this, [cpuView]()
    {
        if (cpuView->charts())
            {
                cpuView->charts()->fitAllCharts();
            }
    });
    connect(resetAllCharts_toolbutton, &QToolButton::clicked, this, [filesView]()
    {
        if (filesView->diskCharts())
            {
                filesView->diskCharts()->resetAllCharts();
            }
    });
    connect(fitAllCharts_toolbutton, &QToolButton::clicked, this, [filesView]()
    {
        if (filesView->diskCharts())
            {
                filesView->diskCharts()->fitAllCharts();
            }
    });
    connect(showhideTop, &QToolButton::clicked, this, &mainContainer::on_showhidebuttons_clicked);
    connect(showhideDump, &QToolButton::clicked, this, &mainContainer::on_showhidebuttons_clicked);
    connect(range_spinbox, &QSpinBox::valueChanged, this, &mainContainer::on_range_spinbox_valueChanged);
    connect(savechartimages_toolbutton, &QToolButton::clicked, this, &mainContainer::on_savechartimages_toolbutton_clicked);
    connect(openDataFolder_toolbutton, &QToolButton::clicked, this, [this]()
    {
        notify::openFolder(this, {AppPaths::sessionDir(datetimefile), AppPaths::statsDir()});
    });
    //a force_chart_rules.json that does not read: said once the window is up
    if (!chartRulesWarning.isEmpty())
        {
            QTimer::singleShot(1500, this, [this]()
            {
                notify::showSavedToast(this, chartRulesWarning, AppPaths::configDir() + "/" + ChartRulesFile::overrideName(), 10000);
            });
        }
    connect(flow_checkbox,&QCheckBox::toggled,chartsTop,&chartManager::setisflow);
    connect(flow_checkbox,&QCheckBox::toggled,chartsDumpsys,&chartManager::setisflow);
    connect(flow_checkbox, &QCheckBox::toggled, cpuView, &CpuMonitorView::setChartFlow);
    cpuView->setChartRange(range_spinbox->value() * 60);
    connect(flow_checkbox, &QCheckBox::toggled, filesView, &FilesView::setChartFlow);
    filesView->setChartRange(range_spinbox->value() * 60);
    //the charts flow by default (connected first: every chart gets it)
    flow_checkbox->setChecked(true);
    connect(moveZoom_toolbutton, &QToolButton::toggled, chartsTop, &chartManager::setMoveZoom);
    connect(moveZoom_toolbutton, &QToolButton::toggled, chartsDumpsys, &chartManager::setMoveZoom);
    connect(moveZoom_toolbutton, &QToolButton::toggled, cpuView, &CpuMonitorView::setChartMoveZoom);
    connect(moveZoom_toolbutton, &QToolButton::toggled, filesView, &FilesView::setChartMoveZoom);

}

mainContainer::~mainContainer()
{
    //the widgets are children of this one (and of its form): deleted with it
    delete ui;
}

/* function that allow to hide one of the chartmanager
 * really it should be better but currently on attempt to hide both
 * it will reaveal both :)
 */
void mainContainer::on_showhidebuttons_clicked()
{
    if (showhideTop->isChecked())
        {
            ui->charts_scrollArea->setHidden(true);
            ui->chartsHeader_lineedit->setHidden(true);
            showhideTop->setToolTip(tr("Show Top"));
        }
    else
        {
            if (ui->chartsDumpsys_scrollArea->isVisible())
                {
                    ui->charts_scrollArea->setHidden(false);
                    ui->chartsHeader_lineedit->setHidden(false);
                    showhideTop->setToolTip(tr("Hide Top"));
                }
            else
                {
                    ui->charts_scrollArea->setHidden(false);
                    ui->chartsHeader_lineedit->setHidden(false);
                    ui->chartsDumpsys_scrollArea->setHidden(false);
                    ui->chartsDumpsysHeader_lineedit->setHidden(false);
                    showhideDump->setChecked(false);
                    showhideTop->setChecked(false);
                    showhideTop->setToolTip(tr("Hide Top"));
                    showhideDump->setToolTip(tr("Hide Dumpsys"));
                }
        }
    if (showhideDump->isChecked())
        {
            if (ui->charts_scrollArea->isVisible())
                {
                    ui->chartsDumpsys_scrollArea->setHidden(true);
                    ui->chartsDumpsysHeader_lineedit->setHidden(true);
                    showhideDump->setToolTip(tr("Show Dumpsys"));
                }
            else
                {
                    ui->chartsDumpsys_scrollArea->setHidden(false);
                    ui->chartsDumpsysHeader_lineedit->setHidden(false);
                    ui->charts_scrollArea->setHidden(false);
                    ui->chartsHeader_lineedit->setHidden(false);
                    showhideTop->setChecked(false);
                    showhideDump->setChecked(false);
                    showhideDump->setToolTip(tr("Hide Dumpsys"));
                    showhideTop->setToolTip(tr("Hide Top"));
                }
        }
    else
        {
            ui->chartsDumpsys_scrollArea->setHidden(false);
            ui->chartsDumpsysHeader_lineedit->setHidden(false);
        }
}

/* slot to coll range changing */
void mainContainer::on_range_spinbox_valueChanged(int range)
{
    //convert to minutes
    chartsTop->setAllRanges(range * 60);
    chartsDumpsys->setAllRanges(range * 60);
    adbViewer_cont->cpuMonitorView->setChartRange(range * 60);
    adbViewer_cont->filesView->setChartRange(range * 60);
}

/* slot to call on image save button
 * the charts into <this run's folder>/saved_charts/<time>/, said in a toast (a click on it opens the folder)
 */
int mainContainer::on_savechartimages_toolbutton_clicked()
{
    const QString chartdatetime = QDateTime::currentDateTime().toString("dd.MM.yyyy_hh.mm.ss.zzz");
    const QString filepath = AppPaths::sessionDir(datetimefile) + "saved_charts/" + chartdatetime + "/";
    if (!QDir().mkpath(filepath))
        {
            notify::showSavedToast(this, tr("Not saved: could not make %1").arg(QDir::toNativeSeparators(filepath)));
            return 0;
        }
    chartsTop->saveAllCharts(filepath + "top_", imageformat_combobox->currentText(), imagewidth_spinbox->value(), imageheight_spinbox->value());
    chartsDumpsys->saveAllCharts(filepath + "dumpsys_", imageformat_combobox->currentText(), imagewidth_spinbox->value(), imageheight_spinbox->value());
    if (chartManager *cpu = adbViewer_cont->cpuMonitorView->charts())
        {
            cpu->saveAllCharts(filepath + "cpu_", imageformat_combobox->currentText(), imagewidth_spinbox->value(), imageheight_spinbox->value());
        }
    if (chartManager *disk = adbViewer_cont->filesView->diskCharts())
        {
            disk->saveAllCharts(filepath + "disk_", imageformat_combobox->currentText(), imagewidth_spinbox->value(), imageheight_spinbox->value());
        }
    const int saved = QDir(filepath).entryList(QDir::Files).size();
    notify::showSavedToast(this, saved > 0 ? tr("Saved %1 charts \u2192 %2").arg(saved).arg(QDir::toNativeSeparators(filepath))
                                           : tr("No chart was saved into %1").arg(QDir::toNativeSeparators(filepath)),
                           filepath);
    return 0;
}

void mainContainer::on_setting_changed()
{
    qCDebug(lcUi).noquote() << "maincontainersettings";
    adbViewer_cont->setadbBinary(AdbClient::locate());
    adbViewer_cont->logcatView->applySettings();
}
