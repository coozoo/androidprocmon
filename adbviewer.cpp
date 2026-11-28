/* Author: Yuriy Kuzin
 */
#include "adbviewer.h"


adbViewer::adbViewer(QWidget *parent) : QWidget(parent)
{
    QSettings s;
    QTextStream cout(stdout);
    //some stuf to handle out different stupid thisng :)
    totalCPUcolumnCounter = 0;
    totalCPUBuffer = "";
    processDumpsysAndroidVersion = "";
    adbBinary = whereAdbExists();
    //to handle over empty policy for an old android I need to know what policy need to be expected,
    //in android 7 "unk" and "er" where added I can't imagine what their purposes
    // at least from android 10 few more added and they're listed here https://android.googlesource.com/platform/system/core/+/android-n-iot-release-polk-at1/libcutils/sched_policy.cpp
    policyList = QString("bg,fg,aa,as,ta,rt,rs,unk,error,er").split(",");

    //toolbox to place each section inside and layout for it
    main_gridlayout = new QGridLayout();
    main_toolbox = new QToolBox();

    //logacat section
    //checkbox to start or stop logcat
    logcatEnable_checkbox = new QCheckBox();
    logcatEnable_checkbox->setObjectName("logcatEnableCheck");
    logcatEnable_checkbox->setText(tr("Enable"));
    logcatEnable_checkbox->setToolTip(tr("Start/Stop logcat"));
    //show hide filter selection
    showFilterSection_checkbox = new QCheckBox();
    showFilterSection_checkbox->setObjectName("logcatShowFilterCheck");
    showFilterSection_checkbox->setText(tr("Hide filter section"));
    showFilterSection_checkbox->setToolTip(tr("Hide filter section"));
    //results of logcat
    logcatAllResultADB_plaintextedit = new QPlainTextEdit();
    logcatAllResultADB_plaintextedit->setObjectName("logcatAllText");
    //results of filtered logcat
    logcatFiltered_plaintextedit = new QPlainTextEdit();
    logcatFiltered_plaintextedit->setObjectName("logcatFilteredText");
    logcatFiltered_plaintextedit->setVisible(true);
    top_spacer = new QSpacerItem(10, 10, QSizePolicy::Maximum, QSizePolicy::Minimum);
    regexp_spacer = new QSpacerItem(10, 10, QSizePolicy::Maximum, QSizePolicy::Minimum);
    //chekcbox to enable filtering
    enableFilter_checkbox = new QCheckBox();
    enableFilter_checkbox->setObjectName("logcatFilterEnableCheck");
    enableFilter_checkbox->setToolTip(tr("Start match monitoring"));
    enableFilter_checkbox->setText(tr("Enable"));
    //combobox with filters (regexp or simple)
    filterCondition_combobox = new QComboBox();
    filterCondition_combobox->setObjectName("logcatFilterCombo");
    filterCondition_combobox->setEditable(true);
    QCompleter* completer = new QCompleter(filterCondition_combobox);
    completer->setCompletionMode(QCompleter::PopupCompletion);
    completer->setCaseSensitivity(Qt::CaseInsensitive);
    filterCondition_combobox->setCompleter(completer);
    filterCondition_combobox->setDuplicatesEnabled(false);
    filterCondition_combobox->setInsertPolicy(QComboBox::NoInsert);
    //shows if condition inside is regexp
    useRegexp_checkbox = new QCheckBox();
    useRegexp_checkbox->setObjectName("logcatRegexpCheck");
    useRegexp_checkbox->setChecked(true);
    useRegexp_checkbox->setText(tr("RegExp"));
    useRegexp_checkbox->setToolTip(tr("Use regexp"));
    //fill out combobox with filters from file
    QFile file(filters_list_filepath + "/filters_list");
    QDir().mkpath(filters_list_filepath) ;
    if (!QFileInfo::exists(filters_list_filepath + "/filters_list"))
        {
            QFile::copy(":/filters_list", filters_list_filepath + "/filters_list");
            QFile(filters_list_filepath + "/filters_list").setPermissions(QFile::WriteUser | QFile::WriteOwner | QFile::WriteGroup | QFile::ReadUser | QFile::ReadOwner | QFile::ReadGroup);
        }
    QString filtersList = ReadFullFile("filters_list");
    foreach (QString string, filtersList.split("\n"))
        {
            if (string != "")
                {
                    filterCondition_combobox->addItem(string.split(",")[0], QVariant(string.split(",")[1]));
                }
        }
    bool filter_index_ok;
    int filter_index_id = s.value(filter_list_id).toInt(&filter_index_ok);
    if (filter_index_ok)
        {
            filterCondition_combobox->setCurrentIndex(filter_index_id);
         on_filterCondition_combobox_currentIndexChanged(filterCondition_combobox->currentIndex());
        }

    //button to save current filter
    rememberFilter_toolbutton = new QToolButton();
    rememberFilter_toolbutton->setToolTip(tr("Save filter"));
    rememberFilter_toolbutton->setIcon(QIcon(QPixmap(":/images/disc-floopy.png")));
    //button to delete current filter
    deleteFilter_toolbutton = new QToolButton();
    deleteFilter_toolbutton->setToolTip(tr("Delete current filter from saved"));
    deleteFilter_toolbutton->setIcon(QIcon(QPixmap(":/images/remove.png")));


    //processlist section
    //lineedit to show errors
    processListStatus_lineedit = new QLineEdit();
    processListStatus_lineedit->setVisible(false);
    //table to store proceses returned by top
    processList_tableview = new QTableView();
    processList_tableview->setObjectName("processListTable");
    processList_tableview->verticalHeader()->setDefaultSectionSize(20);
    processList_tableview->setSelectionBehavior(QAbstractItemView::SelectRows);
    processList_tableview->setEditTriggers(QAbstractItemView::NoEditTriggers);
    processList_tableview->setSortingEnabled(true);
    processList_model = new QStandardItemModel(0, 0, this);
    processList_tableview->setModel(processList_model);

    processList_tableview->horizontalHeader()->setSectionsMovable(true);
    processList_tableview->horizontalHeader()->setDragEnabled(true);
    processList_tableview->horizontalHeader()->setDragDropMode(QAbstractItemView::InternalMove);
    processList_tableview->setContextMenuPolicy(Qt::CustomContextMenu);
    //button to get list of processes
    refreshProcessList_pushbutton = new QPushButton();
    refreshProcessList_pushbutton->setObjectName("processListRefreshButton");
    refreshProcessList_pushbutton->setText(tr("Refresh"));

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
    processTopStatFilter_lineedit->setPlaceholderText(tr("Enter part of app name"));
    //checkbox to enable disable csv file writing
    processTopStatEnableLog_checkbox = new QCheckBox();
    processTopStatEnableLog_checkbox->setObjectName("topLogCheck");
    processTopStatEnableLog_checkbox->setChecked(true);
    processTopStatEnableLog_checkbox->setText(tr("Log"));
    processTopStatEnableLog_checkbox->setToolTip(tr("Enable/disable writing to file"));
    //table for data captured from top
    processTopStat_tableview = new QTableView();
    processTopStat_tableview->setObjectName("topTable");
    processTopStat_tableview->verticalHeader()->setDefaultSectionSize(20);
    processTopStat_tableview->setSelectionBehavior(QAbstractItemView::SelectRows);
    processTopStat_tableview->setEditTriggers(QAbstractItemView::NoEditTriggers);
    processTopStat_tableview->setSortingEnabled(true);
    processTopStat_model = new QStandardItemModel(0, 0, this);
    processTopStat_tableview->setModel(processTopStat_model);
    //lineedit to show top errors
    processTopStatStatus_lineedit = new QLineEdit();
    processTopStatStatus_lineedit->setVisible(false);
    //spinbox to set timeout how often data returned default 5
    processTopStatTimeout_spinbox = new QSpinBox();
    processTopStatTimeout_spinbox->setObjectName("topIntervalSpin");
    processTopStatTimeout_spinbox->setMinimum(2);
    processTopStatTimeout_spinbox->setValue(5);
    processTopStatTimeout_spinbox->setToolTip(tr("Timeout"));
    //perform some actions when timeout is changed
    connect(processTopStatTimeout_spinbox, SIGNAL(valueChanged(int)), this, SLOT(on_processTopStatTimeout_spinbox_valueChanged(int)));
    //make top table little bit more user friendly :)
    processTopStat_tableview->horizontalHeader()->setSectionsMovable(true);
    processTopStat_tableview->horizontalHeader()->setDragEnabled(true);
    processTopStat_tableview->horizontalHeader()->setDragDropMode(QAbstractItemView::InternalMove);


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
    //table for dumpsyss data
    processDumpsysStat_tableview = new QTableView();
    processDumpsysStat_tableview->setObjectName("dumpsysTable");
    processDumpsysStat_tableview->verticalHeader()->setDefaultSectionSize(20);
    processDumpsysStat_tableview->setSelectionBehavior(QAbstractItemView::SelectRows);
    processDumpsysStat_tableview->setEditTriggers(QAbstractItemView::NoEditTriggers);
    processDumpsysStat_tableview->setSortingEnabled(true);
    processDumpsysStat_model = new QStandardItemModel(0, 0, this);
    processDumpsysStat_tableview->setModel(processDumpsysStat_model);
    //lineedit to show errors of dumpsys section
    processDumpsysStatStatus_lineedit = new QLineEdit();
    processDumpsysStatStatus_lineedit->setVisible(false);
    //spinbox to set timeout how often data returned default 5
    processDumpsysStatTimeout_spinbox = new QSpinBox();
    processDumpsysStatTimeout_spinbox->setObjectName("dumpsysIntervalSpin");
    processDumpsysStatTimeout_spinbox->setMinimum(2);
    processDumpsysStatTimeout_spinbox->setValue(5);
    processDumpsysStatTimeout_spinbox->setToolTip(tr("Timeout"));
    connect(processDumpsysStatTimeout_spinbox, SIGNAL(valueChanged(int)), this, SLOT(on_processDumpsysStatTimeout_spinbox_valueChanged(int)));
    //make dumpsys table more user friendly
    processDumpsysStat_tableview->horizontalHeader()->setSectionsMovable(true);
    processDumpsysStat_tableview->horizontalHeader()->setDragEnabled(true);
    processDumpsysStat_tableview->horizontalHeader()->setDragDropMode(QAbstractItemView::InternalMove);

    //labels with android version and sdk
    androidVersion_label = new QLabel();
    androidVersion_label->setObjectName("androidVersionLabel");
    androidVersion_label->setText(tr(" Android: - "));
    androidVersion_label->setStyleSheet("QLabel { background-color : #e8e8e8; color : black; }");

    androidSDK_label = new QLabel();
    androidSDK_label->setObjectName("androidSdkLabel");
    androidSDK_label->setStyleSheet("QLabel { background-color : #e8e8e8; color : black; }");
    androidSDK_label->setText(tr(" SDK: - "));


    connect(this, &adbViewer::androidVersionChanged, this, &adbViewer::on_androidVersionChanged);
    connect(this, &adbViewer::androidSDKChanged, this, &adbViewer::on_androidSDKChanged);


    //layout for device list and refresh button
    toolbar_hboxlayout = new QHBoxLayout();
    //combobox for devices returned by adb
    devicesList_combobox = new QComboBox();
    devicesList_combobox->setObjectName("deviceCombo");
    devicesList_combobox->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    //refresh button to get sevices from adb
    refreshDevices_toolbutton = new QToolButton;
    refreshDevices_toolbutton->setObjectName("refreshDevicesButton");
    refreshDevices_toolbutton->setToolTip(tr("Refresh Devices (All activities will be stopped)"));
    refreshDevices_toolbutton->setText(tr("Refresh"));
    //place devices combobox and refresh button to layout
    toolbar_hboxlayout->addWidget(devicesList_combobox);
    toolbar_hboxlayout->addWidget(androidVersion_label);
    toolbar_hboxlayout->addWidget(androidSDK_label);
    toolbar_hboxlayout->addWidget(refreshDevices_toolbutton);
    //add it to main layout
    main_gridlayout->addLayout(toolbar_hboxlayout, 0, 0);
    //and add toolbox to main layout
    main_gridlayout->addWidget(main_toolbox, 1, 0);


    //logcat section composing
    QGridLayout *logcat_gridlayout = new QGridLayout();
    topLogcat_gridlayout = new QGridLayout();
    regexpLogcat_gridlayout = new QGridLayout();
    QGroupBox *logcat_groupbox = new QGroupBox();
    logcat_groupbox->setLayout(logcat_gridlayout);
    topLogcat_gridlayout->addWidget(logcatEnable_checkbox, 0, 0);
    topLogcat_gridlayout->addWidget(showFilterSection_checkbox, 0, 1);
    topLogcat_gridlayout->addItem(top_spacer, 0, 2, 1, 2);
    logcat_gridlayout->addLayout(topLogcat_gridlayout, 0, 0);
    logcat_gridlayout->addWidget(logcatAllResultADB_plaintextedit, 1, 0);
    regexpLogcat_gridlayout->addWidget(enableFilter_checkbox, 0, 0);
    regexpLogcat_gridlayout->addWidget(filterCondition_combobox, 0, 1, 1, 2);
    regexpLogcat_gridlayout->addWidget(rememberFilter_toolbutton, 0, 3);
    regexpLogcat_gridlayout->addWidget(deleteFilter_toolbutton, 0, 4);
    regexpLogcat_gridlayout->addWidget(useRegexp_checkbox, 0, 5);
    logcat_gridlayout->addLayout(regexpLogcat_gridlayout, 2, 0);
    logcat_gridlayout->addItem(regexp_spacer, 2, 4);
    logcat_gridlayout->addWidget(logcatFiltered_plaintextedit, 3, 0);

    //list of process section composing
    QGridLayout *processlist_gridlayout = new QGridLayout();
    QGroupBox *processlist_groupbox = new QGroupBox();
    processlist_groupbox->setLayout(processlist_gridlayout);
    processlist_gridlayout->addWidget(refreshProcessList_pushbutton, 0, 0);
    processlist_gridlayout->addWidget(processList_tableview, 1, 0);
    processlist_gridlayout->addWidget(processListStatus_lineedit, 2, 0);

    //top results section composing
    QGridLayout *processTopStat_gridlayout = new QGridLayout();
    QGroupBox *processTopStat_groupbox = new QGroupBox();
    processTopStat_groupbox->setLayout(processTopStat_gridlayout);
    processTopStat_gridlayout->addWidget(processTopStatFilter_lineedit, 0, 0);
    processTopStat_gridlayout->addWidget(processTopStatTimeout_spinbox, 0, 1);
    processTopStat_gridlayout->addWidget(processTopStatStartStop_pushbutton, 0, 2);
    processTopStat_gridlayout->addWidget(processTopStatEnableLog_checkbox, 0, 3);
    processTopStat_gridlayout->addWidget(processTopStatClear_toolbutton, 0, 4);
    processTopStat_gridlayout->addWidget(processTopStat_tableview, 1, 0, 1, 5);
    processTopStat_gridlayout->addWidget(processTopStatStatus_lineedit, 2, 0, 1, 5);

    //dumpsys presults section composing
    QGridLayout *processDumpsysStat_gridlayout = new QGridLayout();
    QGroupBox *processDumpsysStat_groupbox = new QGroupBox();
    processDumpsysStat_groupbox->setLayout(processDumpsysStat_gridlayout);
    processDumpsysStat_gridlayout->addWidget(processDumpsysStatFilter_lineedit, 0, 0);
    processDumpsysStat_gridlayout->addWidget(processDumpsysStatTimeout_spinbox, 0, 1);
    processDumpsysStat_gridlayout->addWidget(processDumpsysStatStartStop_pushbutton, 0, 2);
    processDumpsysStat_gridlayout->addWidget(processDumpsysStatEnableLog_checkbox, 0, 3);
    processDumpsysStat_gridlayout->addWidget(processDumpsysStatClear_toolbutton, 0, 4);
    processDumpsysStat_gridlayout->addWidget(processDumpsysStat_tableview, 1, 0, 1, 5);
    processDumpsysStat_gridlayout->addWidget(processDumpsysStatStatus_lineedit, 2, 0, 1, 5);



    QMainWindow *execute_mainwindow = new QMainWindow(this);
    execute_mainwindow->setAnimated(true);
    execute_mainwindow->setDockNestingEnabled(true);
    execute_mainwindow->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    execute_mainwindow->setMinimumHeight(200);
    execute_mainwindow->setMinimumWidth(150);
    execute_dock = new adbExecute(execute_mainwindow);
    execute_dock->setadbBinary(getadbBinary());
    connect(this, SIGNAL(androidDeviceChanged(QString)), execute_dock, SLOT(on_androidDeviceChanged(QString)));


    //place all composed sections onto tollboxes
    //0
    main_toolbox->addItem(logcat_groupbox, tr("Logcat"));
    main_toolbox->setItemIcon(0, QIcon(QPixmap(":/images/notepad.png")));
    //1
    main_toolbox->addItem(execute_mainwindow, tr("Execute"));
    main_toolbox->setItemIcon(1, QIcon(QPixmap(":/images/execute.png")));
    //2
    main_toolbox->addItem(processlist_groupbox, tr("Process List"));
    main_toolbox->setItemIcon(2, QIcon(QPixmap(":/images/tree.png")));
    //3
    main_toolbox->addItem(processTopStat_groupbox, tr("Top Process Stat Log"));
    main_toolbox->setItemIcon(3, QIcon(QPixmap(":/images/right.png")));
    //4
    main_toolbox->addItem(processDumpsysStat_groupbox, tr("Dumpsys Proc meminfo"));
    main_toolbox->setItemIcon(4, QIcon(QPixmap(":/images/right.png")));
    //5
    //main_toolbox->addItem(execute_mainwindow,"test");
    //main_toolbox->setItemIcon(5,QIcon(QPixmap(":/images/execute.png")));




    parent->setLayout(main_gridlayout);

    //init three process objects
    //logcat
    proc = new QProcess();

    //top process
    processTopStatExec = new QProcess();

    /* below a a lot connections to make me mad
     * but with them it works :)
     * and you will find just a few more lines without connect */

    //change refresh devices connections
    connect(refreshDevices_toolbutton, SIGNAL(clicked()), this, SLOT(on_refreshDevices_toolbutton_clicked()));
    connect(devicesList_combobox, SIGNAL(currentIndexChanged(int)), this, SLOT(on_devicesList_combobox_currentIndexChanged(int)));
    connect(devicesList_combobox, SIGNAL(currentIndexChanged(int)), this, SLOT(getDeviceInfo(int)));

    //on logcat stopped and started
    connect(proc, SIGNAL(finished(int)), this, SLOT(on_proc_closed(int)));
    connect(proc, SIGNAL(started()), this, SLOT(on_proc_started()));

    //update list of devices after app start
    on_refreshDevices_toolbutton_clicked();

    //not using anymore
    //connect(proc, SIGNAL(readyReadStandardError()), this, SLOT(updateError()));
    //connect(proc, SIGNAL(readyReadStandardOutput()), this, SLOT(updateText()));

    //on logcat received text
    connect(proc, SIGNAL(readyRead()), this, SLOT(updateText()));

    //refresh process list button connect
    connect(refreshProcessList_pushbutton, SIGNAL(clicked()), this, SLOT(getProcesslist()));
    //right click and menu handler for process list table
    connect(processList_tableview, SIGNAL(customContextMenuRequested(const QPoint &)), this, SLOT(ShowContextMenu_processList_tableview(const QPoint &)));

    //clear top table button clicked
    connect(processTopStatClear_toolbutton, SIGNAL(clicked()), this, SLOT(on_processTopStatClear_toolbutton_clicked()));
    //stopstart monitor button clicked
    connect(processTopStatStartStop_pushbutton, SIGNAL(clicked()), this, SLOT(on_processTopStatStartStop_pushbutton_clicked()));
    //read top output
    connect(processTopStatExec, SIGNAL(readyReadStandardOutput()), this, SLOT(processTopStatUpdateText()));
    //if top closed
    connect(processTopStatExec, SIGNAL(finished(int)), this, SLOT(on_processTopStat_closed(int)));
    //if row inserted into top table
    connect(processTopStat_model, SIGNAL(rowsInserted(QModelIndex, int, int)), this, SLOT(on_processTopStat_rowsInserted(QModelIndex, int, int)));

    //clear dumpsys button clicked
    connect(processDumpsysStatClear_toolbutton, SIGNAL(clicked()), this, SLOT(on_processDumpsysStatClear_toolbutton_clicked()));
    //start stop dumpsys monitor
    connect(processDumpsysStatStartStop_pushbutton, SIGNAL(clicked()), this, SLOT(on_processDumpsysStatStartStop_pushbutton_clicked()));
    //connect emitted internaly signal when timer stopped as there is no internal signal for this
    connect(this, SIGNAL(dumpsysProcStarted()), this, SLOT(on_dumpsysProcStarted()));
    connect(this, SIGNAL(dumpsysProcStopped()), this, SLOT(on_dumpsysProcStopped()));
    //call when timer timeout
    connect(&dumpsysProcTimer, SIGNAL(timeout()), this, SLOT(on_dumpsysProcTimer()));


    //enable logcat
    connect(logcatEnable_checkbox, SIGNAL(clicked()), this, SLOT(on_logcatEnable_checkbox_clicked()));
    //show hide filter section
    connect(showFilterSection_checkbox, SIGNAL(clicked()), this, SLOT(on_showFilterSection_checkbox_clicked()));
    //on save filter action
    connect(rememberFilter_toolbutton, SIGNAL(clicked()), this, SLOT(on_rememberFilter_toolbutton_clicked()));
    //catch enter and connect it on save filter action
    connect(filterCondition_combobox->lineEdit(), SIGNAL(returnPressed()), this, SLOT(on_rememberFilter_toolbutton_clicked()));
    //on delete filter action
    connect(deleteFilter_toolbutton, SIGNAL(clicked()), this, SLOT(on_deleteFilter_toolbutton_clicked()));
    //filter changed
    connect(filterCondition_combobox, SIGNAL(currentIndexChanged(int)), this, SLOT(on_filterCondition_combobox_currentIndexChanged(int)));

    //emitted siganl to override file
    connect(this, SIGNAL(RewriteFullFileSignal(QString, QString)), this, SLOT(on_RewriteFullFileSignal(QString, QString)));

    connect(this, &adbViewer::adbPath_changed, this, &adbViewer::on_adbPath_changed);

}

/*everything should be killed hope I didn't miss something*/
adbViewer::~adbViewer()
{
    logcatFiltered_plaintextedit->deleteLater();
    if (proc->processId() > 0)
        {
            proc->close();
            proc->deleteLater();
        }
}

/*connect top spinbox timeout to dumpsys*/
void adbViewer::on_processTopStatTimeout_spinbox_valueChanged(int value)
{
    processDumpsysStatTimeout_spinbox->setValue(value);
}

/*connect dumpsys spinbox timeout to top*/
void adbViewer::on_processDumpsysStatTimeout_spinbox_valueChanged(int value)
{
    processTopStatTimeout_spinbox->setValue(value);
}

/*Slot if logcat checkbox marked call start function if no - close process*/
void adbViewer::on_logcatEnable_checkbox_clicked()
{
    if (logcatEnable_checkbox->isChecked())
        {
            startlogcat();
        }
    else
        {
            proc->close();
        }

}
/* Slot on devices list current index changed
 * close commandline process
 * close logcat process
 * and restart logcat process if checkbox activted
 */
void adbViewer::on_devicesList_combobox_currentIndexChanged(int)
{

    if (proc->isOpen())
        {
            proc->close();
        }
    if (logcatEnable_checkbox->isChecked())
        {
            startlogcat();
        }
    setandroidDevice(this->devicesList_combobox->currentText());
}

/* Slot on logcat process closed */
void adbViewer::on_proc_closed(int reason)
{
    QTextStream cout(stdout);
    cout << reason << Qt::endl;
    if (proc->isOpen())
        {
            proc->close();
        }
    logcatFiltered_plaintextedit->appendPlainText("####### Adb closed " + QString::number(reason) + " #######");
    logcatAllResultADB_plaintextedit->appendPlainText("####### Adb closed " + QString::number(reason) + " #######");
    logcatEnable_checkbox->setChecked(false);
}

/* Slot on logcat started */
void adbViewer::on_proc_started()
{
    if (devicesList_combobox->count() > 0 && devicesList_combobox->currentText() != "")
        {
            logcatFiltered_plaintextedit->appendPlainText("####### New connection established to: " + devicesList_combobox->currentText() + " #######");
            logcatAllResultADB_plaintextedit->appendPlainText("####### New connection established to: " + devicesList_combobox->currentText() + " #######");
        }
}

/* simply function to start logcat  */
void adbViewer::startlogcat()
{
//later i will add this possibility
//    The priority is one of the following character values, ordered from lowest to highest priority:
//    V — Verbose (lowest priority)
//    D — Debug
//    I — Info (default priority)
//    W — Warning
//    E — Error
//    F — Fatal
//    S — Silent (highest priority, on which nothing is ever printed)
    if (proc->processId() == 0)
        {
            qDebug()<<adbBinary<< "-s" << devicesList_combobox->currentText() << "logcat";
            proc->start(adbBinary, QStringList() << "-s" << devicesList_combobox->currentText() << "logcat");
        }
}

/* Slot on refresh devices button clicked
 * close execute process
 * clear combobox and run adb devices
 * capture devices using regexp
 * dumpsys and top monitors will be stopped too
 */
void adbViewer::on_refreshDevices_toolbutton_clicked()
{
    devicesList_combobox->clear();
    QString result;
    result = executeADBCommand("devices");
    QTextStream cout(stdout);
    qDebug() << result;

    foreach (const QString &device, parsers::parseAdbDevices(result))
        {
            devicesList_combobox->addItem(device);
        }
    setandroidDevice(devicesList_combobox->currentText());
    //clearProcesslist();
    on_processDumpsysStatStartStop_pushbutton_clicked();
    on_processTopStatStartStop_pushbutton_clicked();

}

/* function useful to execute small adb commands in short time
 * execute any adb command and wait for result to return it
 * (maybe it's the reason of small glitching during dumpsys I will try to replace it later)
 */
QString adbViewer::executeADBCommand(QString adbCommand)
{
    QString result;
    QProcess adbexec;
    adbexec.setProcessChannelMode(QProcess::MergedChannels);
    //adbexec.start(adbBinary + " " + adbCommand);
    adbexec.start(adbBinary, adbCommand.split(' '));
    qDebug()<<"executeADBCommand: "<<adbBinary<<adbCommand.split(' ');
    if (adbexec.waitForStarted())
        {
            adbexec.waitForFinished();
            result = adbexec.readAllStandardOutput();
            if (result == "")
                {result = adbexec.readAll();}
        }
 else {
    qDebug() << "ADB process failed to start:" << adbexec.errorString();
}
    adbexec.close();
    return result;

// Found in one of forums. I like this implementation of exec but need to test what is better somewhen
//    QString result;
//    QEventLoop looper;
//    QProcess *p = new QProcess(&looper);
//    p->setProcessChannelMode(QProcess::MergedChannels);
//    QObject::connect(p,static_cast<void(QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished),&looper,&QEventLoop::quit);
//    QObject::connect(p,&QProcess::errorOccurred,[&result]()->void{qDebug("Error in Process"); result.clear();});
//    QObject::connect(p,&QProcess::errorOccurred,&looper,&QEventLoop::quit);
//    QObject::connect(p,&QProcess::readyReadStandardOutput,[p,&result]()->void{result+=p->readAllStandardOutput();});
//    const QString c = QString(adbBinary + " " + adbCommand);
//    p->start(c);
//    looper.exec();
//    p->deleteLater();
//    return result;
}

//not connected slot anymore
void adbViewer::updateError()
{
    QString appendText(proc->readAll());
    //if(appendText.contains("I/GCM-MESSAGE-PAYLOD")){
    if (appendText != "")
        {
            logcatFiltered_plaintextedit->appendPlainText(appendText);
        }
    //}
}
/* function to capture logcat output and handle filters
 * maybe it can be extended later with highlighting
 */
void adbViewer::updateText()
{
    //QString appendText(proc->readAll());
    QList<QByteArray> rawLines;
    while (proc->canReadLine())
        {
            rawLines.append(proc->readLine());
        }
    parsers::LogcatChunk chunk = parsers::filterLogcatLines(rawLines, enableFilter_checkbox->isChecked(), useRegexp_checkbox->isChecked(), filterCondition_combobox->currentText());

    logcatAllResultADB_plaintextedit->appendPlainText(chunk.appendText);
    if (chunk.simpleMatchesHtml != "")
        {
            logcatFiltered_plaintextedit->appendHtml(chunk.simpleMatchesHtml);
        }
    for (int i = 0; i < chunk.regexpMatchesHtml.count(); i++)
        {
            logcatFiltered_plaintextedit->appendHtml(chunk.regexpMatchesHtml[i]);
            emit regexpMessageReceived(chunk.regexpPayloads[i]);
        }
}


/* Function to get process list by executing top command
 * maybe you will find this parsing dumb (so you'll be right)
 * yes confirmed it's dumb
 * but in order to handle old and new devices it will be dumber
 */
void adbViewer::getProcesslist()
{
    clearProcesslist();
    QTextStream cout(stdout);
    //run top one time with delay one second
    QString command = "-s " + devicesList_combobox->currentText() + " shell " + topCommand + " -n 1 -d 1";
    cout << "topversion:" << gettopVersion() << ";" << Qt::endl;
    if (gettopVersion().toLower().contains("toybox"))
        {
            command += " -b -o Pid,User,PR,NI,VIRT,RES,SHR,S,%CPU,%MEM,pcy,Name";
        }
    else if (gettopVersion().toLower().contains("busybox"))
        {
            command += " -b";
        }
    cout << command << Qt::endl;
    QString result;
    result = executeADBCommand(command);
    parsers::parseTopProcessList(result, gettopVersion(), policyList, processList_model);
    processList_tableview->resizeColumnsToContents();
}

/* not connected slots for errors from top
 * and maybe later i will delete them
 * getProcesslist_error()
 * getProcesslist_standard()
 * on_topProcessExec_closed(int reason)
 */
void adbViewer::getProcesslist_error()
{
    QProcess *topProcessExec = static_cast<QProcess *>(sender());
    QString appendText(topProcessExec->readAll());
    QTextStream cout(stdout);
    cout << appendText << Qt::endl;
    processListStatus_lineedit->setText("Error: " + appendText + " " + topProcessExec->errorString());
    processListStatus_lineedit->setVisible(true);
    if (topProcessExec->isOpen())
        {
            topProcessExec->close();
        }
    if (topProcessExec->processId() > 0)
        {
            topProcessExec->deleteLater();
        }
    refreshProcessList_pushbutton->setDisabled(false);
}

void adbViewer::getProcesslist_standard()
{
    QProcess *topProcessExec = static_cast<QProcess *>(sender());
    QString appendText(topProcessExec->readAll());
    QTextStream cout(stdout);
    cout << appendText << Qt::endl;
    if (topProcessExec->isOpen())
        {
            topProcessExec->close();
        }
    if (topProcessExec->processId() > 0)
        {
            topProcessExec->deleteLater();
        }
    refreshProcessList_pushbutton->setDisabled(false);
}

void adbViewer::on_topProcessExec_closed(int reason)
{
    QProcess *topProcessExec = static_cast<QProcess *>(sender());
    QTextStream cout(stdout);
    cout << reason << Qt::endl;
    processListStatus_lineedit->setText(processListStatus_lineedit->text() + " Adb closed " + QString::number(reason));
    processListStatus_lineedit->setVisible(true);
    if (topProcessExec->isOpen())
        {
            topProcessExec->close();
        }
    if (topProcessExec->processId() > 0)
        {
            topProcessExec->deleteLater();
        }
    refreshProcessList_pushbutton->setDisabled(false);
}

/* function to clear process list table
*/
void adbViewer::clearProcesslist()
{

    processList_tableview->clearSelection();
    processList_model->setRowCount(0);
    processList_model->setColumnCount(0);

}

/* function that launching top process with delay
 * yes I know there is code dublication...
 */
void adbViewer::startProcessTopStat()
{

    totalCPUcolumnCounter = 0;
    totalCPUBuffer = "";
    if (processTopStatExec->processId() == 0)
        {
            if (processTopStatFilter_lineedit->text() != "")
                {
                    //get headers
                    QString headercommand = "-s " + devicesList_combobox->currentText() + " shell " + topCommand + " -n 1 -d 1";
                    if (gettopVersion().toLower().contains("toybox"))
                        {
                            headercommand += " -b -o Pid,User,PR,NI,VIRT,RES,SHR,S,%CPU,%MEM,pcy,Name|grep -v grep";
                        }
                    else if (gettopVersion().toLower().contains("busybox"))
                        {
                            headercommand += " -b |grep -v grep";
                        }
                    headercommand += "|grep -i pid|grep -i cpu";
                    QTextStream cout(stdout);
                    cout << "headercommand: " << headercommand << Qt::endl;
                    QString result;
                    result = executeADBCommand(headercommand);
                    //get system data and "headers" actually all of this in one row
                    QString totalcpucommand = "-s " + devicesList_combobox->currentText() + " shell " + topCommand + " -n 1 -d 1";
                    if (gettopVersion().toLower().contains("toybox"))
                        {
                            totalcpucommand += " -b -o Pid,User,PR,NI,VIRT,RES,SHR,S,%CPU,%MEM,pcy,Name";
                            totalcpucommand += "|grep -v grep|grep user|grep sys";
                        }
                    else if (gettopVersion().toLower().contains("busybox"))
                        {
                            totalcpucommand += " -b";
                            totalcpucommand += "|grep -v grep|grep usr|grep sys";
                        }
                    else
                        {
                            totalcpucommand += "|grep User|grep System";
                        }
                    cout << "totalcpucommand: " << totalcpucommand << Qt::endl;
                    // remove all multiple spaces
                    QString resulttotalcpu;
                    resulttotalcpu = executeADBCommand(totalcpucommand);
                    totalCPUcolumnCounter = parsers::buildTopMonitorHeaders(result, resulttotalcpu, gettopVersion(), processTopStat_model);
                    processTopStat_tableview->resizeColumnsToContents();
                    //actually here is the start top with delay parameter
                    //tried a lot of devices looks like this way should work
                    //to get system and process data
                    //QString command = adbBinary + " -s " + devicesList_combobox->currentText() + " shell " + topCommand + " -d " + processTopStatTimeout_spinbox->text();
                    QString command = topCommand + " -d " + processTopStatTimeout_spinbox->text();
                    if (gettopVersion().toLower().contains("toybox"))
                        {
                            command += " -b -o Pid,User,PR,NI,VIRT,RES,SHR,S,%CPU,%MEM,pcy,Name ";
                            command += " |grep -v grep| grep --line-buffered -E '" + processTopStatFilter_lineedit->text() + "$|user.*sys'| cat";
                        }
                    else if (gettopVersion().toLower().contains("busybox"))
                        {
                            command += " -b";
                            command += " |grep -v grep| grep --line-buffered -E '" + processTopStatFilter_lineedit->text() + "$|usr.*sys'| cat";
                        }
                    cout << command << Qt::endl;
                        QStringList adbArgs;
                        adbArgs << "-s" << devicesList_combobox->currentText() << "shell" << command;

                    processTopStatExec->start(adbBinary, adbArgs);
                    processTopStatFilter_lineedit->setEnabled(false);
                    processTopStatTimeout_spinbox->setEnabled(false);
                    processTopStatStartStop_pushbutton->setText(tr("Stop"));
                    main_toolbox->setItemIcon(3, QIcon(QPixmap(":/images/right_green.png")));
                }
        }
}

//slot on clear top table button
void adbViewer::on_processTopStatClear_toolbutton_clicked()
{
    clearProcessTopStat();
}

//slot on start stop top button
void adbViewer::on_processTopStatStartStop_pushbutton_clicked()
{
    if (processTopStatExec->processId() == 0)
        {
            startProcessTopStat();
        }
    else
        {
            processTopStatExec->close();
        }
}

//stop and clear top table
void adbViewer::clearProcessTopStat()
{
    if (processTopStatExec->processId() != 0)
        {
            processTopStatExec->close();
        }
    processTopStat_tableview->clearSelection();
    processTopStat_model->setRowCount(0);
    processTopStat_model->setColumnCount(0);
}

//slot on top process closed
void adbViewer::on_processTopStat_closed(int reason)
{
    processTopStatFilter_lineedit->setEnabled(true);
    processTopStatTimeout_spinbox->setEnabled(true);
    processTopStatStatus_lineedit->setText("Adb closed " + QString::number(reason));
    processTopStatStartStop_pushbutton->setText(tr("Start"));
    main_toolbox->setItemIcon(3, QIcon(QPixmap(":/images/right.png")));
}
//slot to handle when new data from top process received
void adbViewer::processTopStatUpdateText()
{
    QTextStream cout(stdout);
    //timestamp date
    QString dt = QDateTime::currentDateTime().toString("dd/MM/yyyy_hh:mm:ss");
    QString appendText(processTopStatExec->readAll());
    int rowj = parsers::parseTopMonitorChunk(appendText, dt, gettopVersion(), processTopStatFilter_lineedit->text(), devicesList_combobox->currentText(),
                                            policyList, totalCPUcolumnCounter, totalCPUBuffer, processTopStat_model,
                                            [this](const QString &command) { return executeADBCommand(command); });
    if (rowj >= 0)
        {
            //write top process stat into file
            QString headersList = "";
            QString logLine = "";
            QString pidcur = "";
            QString namecur = "";
            if (processTopStatEnableLog_checkbox->isChecked())
                {
                    parsers::modelRowToCsv(processTopStat_model, rowj, headersList, logLine, pidcur, namecur);
                    QTextStream cout(stdout);
                    cout << headersList << Qt::endl << logLine << Qt::endl;
                    writeStatCSV(namecur + "_" + pidcur + "_top", logLine, headersList);
                }
            emit processTopStatNewData(headersList, logLine);
            processTopStat_tableview->resizeColumnsToContents();
            //scrolltable on new row if it's bottom position
            if (processTopStat_tableview->verticalScrollBar()->value() == processTopStat_tableview->verticalScrollBar()->maximum())
                {
                    processTopStat_tableview->scrollToBottom();
                }
        }


}

/* function to get header id by name from process list table
 * columnName - case sensetive
 * return: id of column or -1 if not found
 */
int adbViewer::getHeaderIDbyNameOfProcessList(QString columnName)
{
    for (int i = 0; i < processList_model->columnCount(); i++)
        {
            if (processList_model->headerData(i, Qt::Horizontal).toString().toLower().contains(columnName.toLower()))
                {
                    return i;
                }
        }
    return -1;
}

/* function to get header id by name from top monitor table
 * columnName - case sensetive
 * return: id of column or -1 if not found
 */
int adbViewer::getHeaderIDbyNameOfProcessTopStat(QString columnName)
{
    for (int i = 0; i < processTopStat_model->columnCount(); i++)
        {
            if (processTopStat_model->headerData(i, Qt::Horizontal).toString().toLower().contains(columnName.toLower()))
                {
                    return i;
                }
        }
    return -1;
}

/* function to get header id by name from dumpsys monitor table
 * columnName - case sensetive
 * return: id of column or -1 if not found
 */
int adbViewer::getHeaderIDbyNameOfProcessDumpsysStat(QString columnName)
{
    for (int i = 0; i < processDumpsysStat_model->columnCount(); i++)
        {
            if (processDumpsysStat_model->headerData(i, Qt::Horizontal).toString().toLower().contains(columnName.toLower()))
                {
                    return i;
                }
        }
    return -1;
}

/* show custom menu when right click on process list table
 * monitor - will start dumpsys timer and top process to monitor and collect the data
 */
void adbViewer::ShowContextMenu_processList_tableview(const QPoint &pos)
{
    QTableView *tableview = static_cast<QTableView *>(sender());
    // for most widgets

    QPoint globalPos = tableview->mapToGlobal(pos);
    // for QAbstractScrollArea and derived classes you would use:
    // QPoint globalPos = myWidget->viewport()->mapToGlobal(pos);

    QMenu myMenu;
    QAction *monitor;
    monitor = myMenu.addAction("Monitor Process");
//    QAction *enableLog;
//    enableLog=myMenu.addAction("Enable Log");
//    enableLog->setCheckable(true);
//    if(getenableDiffLog())
//    {
//        enableLog->setChecked(true);
//    }
//    else
//    {
//        enableLog->setChecked(false);
//    }


    QAction *selectedItem = myMenu.exec(globalPos);
    if (selectedItem == monitor)
        {
            if (processTopStatExec->processId() == 0)
                {
                    int columnid = getHeaderIDbyNameOfProcessList("name");
                    int rowid = tableview->selectionModel()->currentIndex().row();
                    QTextStream cout(stdout);
                    cout << tableview->model()->index(rowid, columnid).data().toString() << Qt::endl;
                    processTopStatFilter_lineedit->setText(tableview->model()->index(rowid, columnid).data().toString());
                    processTopStatStartStop_pushbutton->click();
                }
            else
                {
                    QTextStream cout(stdout);
                    cout << "another process monitor already started" << Qt::endl;
                }
            if (!dumpsysProcTimer.isActive())
                {
                    int columnid = getHeaderIDbyNameOfProcessList("name");
                    int rowid = tableview->selectionModel()->currentIndex().row();
                    QTextStream cout(stdout);
                    cout << tableview->model()->index(rowid, columnid).data().toString() << Qt::endl;
                    processDumpsysStatFilter_lineedit->setText(tableview->model()->index(rowid, columnid).data().toString());
                    processDumpsysStatStartStop_pushbutton->click();
                }
            else
                {
                    QTextStream cout(stdout);
                    cout << "another dumpsys already launched" << Qt::endl;
                }
        }
//    else if (selectedItem==enableLog)
//    {
//        if(getenableDiffLog())
//        {
//            setenableDiffLog(false);
//            enableLog->setChecked(false);
//        }
//        else
//        {
//            setenableDiffLog(true);
//            enableLog->setChecked(true);
//        }

//    }
}

/* do something when new row added to top table
 */
void adbViewer::on_processTopStat_rowsInserted(const QModelIndex, int, int)
{

}

/* Function to write parsed data into CSV file
 * appendFileName - some part of file name
 * logLine - actually lin with data
 * headersList - headears
 * currently csv can be jammed because dumpsys data can add columns on the fly
 * need to add some handling for that to detect column increasing
 */
void adbViewer::writeStatCSV(QString appendFileName, QString logLine, QString headersList)
{
    QTextStream cout(stdout);
#ifdef Q_OS_WIN
    QString rootstatsdir = qApp->applicationDirPath();
    QString statsdirlocation = "/stats/";
#endif
#if defined(Q_OS_LINUX) || defined(Q_OS_MAC)
    QString rootstatsdir = QDir::home().absolutePath();
    QString statsdirlocation = "/androidprocmon/stats/";
#endif
    QString filepath = rootstatsdir + statsdirlocation + getstrDateTimeFile() + "/";
    parsers::writeStatCSVFile(filepath, appendFileName, logLine, headersList);
}

// slot on clear dumpsys button clicked
void adbViewer::on_processDumpsysStatClear_toolbutton_clicked()
{
    clearProcessDumpsysStat();
}

//Function to clear dumpsys table
void adbViewer::clearProcessDumpsysStat()
{
    processDumpsysStat_tableview->clearSelection();
    processDumpsysStat_model->setRowCount(0);
    processDumpsysStat_model->setColumnCount(0);
}

/* slot on dumpsys timer stopped */
void adbViewer::on_dumpsysProcStopped()
{
    processDumpsysStatStartStop_pushbutton->setText(tr("Start"));
    main_toolbox->setItemIcon(4, QIcon(QPixmap(":/images/right.png")));
    processDumpsysStatFilter_lineedit->setEnabled(true);
    processDumpsysStatTimeout_spinbox->setEnabled(true);
}

/* slot on dumpsys timer started */
void adbViewer::on_dumpsysProcStarted()
{
    processDumpsysStatStartStop_pushbutton->setText(tr("Stop"));
    main_toolbox->setItemIcon(4, QIcon(QPixmap(":/images/right_green.png")));
    processDumpsysStatFilter_lineedit->setEnabled(false);
    processDumpsysStatTimeout_spinbox->setEnabled(false);
}

/* Slot on button dumpsys stop start clicked
 * sop start timer and emit signals for that
 */
void adbViewer::on_processDumpsysStatStartStop_pushbutton_clicked()
{
    if (processDumpsysStatFilter_lineedit->text() != "")
        {
            if (dumpsysProcTimer.isActive())
                {
                    dumpsysProcTimer.stop();
                    processDumpsysAndroidVersion = "";
                    emit dumpsysProcStopped();
                }
            else
                {
                    processDumpsysAndroidVersion = executeADBCommand("-s " + devicesList_combobox->currentText() + " shell getprop ro.build.version.release").trimmed();
                    QTextStream cout(stdout);
                    cout << "Android Version: " << processDumpsysAndroidVersion << Qt::endl;
                    dumpsysProcTimer.start(processDumpsysStatTimeout_spinbox->value() * 1000);
                    emit dumpsysProcStarted();
                }
        }
}

/* Slot connected to dumpsys timer
 * here's launched dumpsys and parse all the data to table
 */
void adbViewer::on_dumpsysProcTimer()
{
    QTextStream cout(stdout);
    cout << "dumpsys triggered" << Qt::endl;
    QString dt = QDateTime::currentDateTime().toString("dd/MM/yyyy_hh:mm:ss");

    QString result = executeADBCommand("-s " + devicesList_combobox->currentText() + " shell dumpsys meminfo " + processDumpsysStatFilter_lineedit->text());

    //another stupid parsing
    parsers::DumpsysLines parsed = parsers::parseDumpsysMeminfo(result, processDumpsysStatFilter_lineedit->text(), dt);
    if (parsed.valid)
        {
            parsers::appendDumpsysRow(parsed.headerLine, parsed.dataLine, processDumpsysStat_model);


            int rowj = processDumpsysStat_model->rowCount() - 1;
            //write top process stat into file
            QString headersList = "";
            QString logLine = "";
            QString pidcur = "";
            QString namecur = "";
            if (processDumpsysStatEnableLog_checkbox->isChecked())
                {
                    parsers::modelRowToCsv(processDumpsysStat_model, rowj, headersList, logLine, pidcur, namecur);
                    QTextStream cout(stdout);
                    cout << headersList << Qt::endl << logLine << Qt::endl;
                    writeStatCSV(namecur + "_" + pidcur + "_dumpsys", logLine, headersList);
                }
            emit processDumpsysStatNewData(headersList, logLine);

            if (processDumpsysStat_model->rowCount() < 3)
                {
                    processDumpsysStat_tableview->resizeColumnsToContents();
                }
            if (processDumpsysStat_tableview->verticalScrollBar()->value() == processDumpsysStat_tableview->verticalScrollBar()->maximum())
                {
                    processDumpsysStat_tableview->scrollToBottom();
                }

        }
    else
        {
            QTextStream cout(stdout);
            cout << "No such process or incorrect output" << Qt::endl;
        }
}

/* Function to read full file
 * strPath - path start from application dir
 * return: file contents or empty
 */
QString adbViewer::ReadFullFile(QString strPath)
{
    QFile file(filters_list_filepath + "/" + strPath);
    QString filetext = QString();
    if (!file.exists())
        {
            return "";
        }
    else
        {
            file.open(QIODevice::ReadOnly);
            filetext = file.readAll();
            file.close();

        }

    return filetext;
}


/* slot to write custom string into custom file (file wil be overrided)
 * strPath - file path
 * appendString - string to append (can contain multiline)
 */
void adbViewer::on_RewriteFullFileSignal(QString strPath, QString appendString)
{
    QFile outFile(filters_list_filepath + "/" + strPath);
    outFile.open(QIODevice::WriteOnly);
    QTextStream textStream(&outFile);
    textStream << appendString << Qt::endl;
    outFile.close();
}

/* Slot on remember current filter button clicked
 * add to filter combobox list and rewrite file with values
 */
void adbViewer::on_rememberFilter_toolbutton_clicked()
{
    QString currenttext = filterCondition_combobox->currentText();
    int testindex = 0;
    testindex = filterCondition_combobox->findText(currenttext);
    if (testindex == -1)
        {
            filterCondition_combobox->addItem(currenttext, QVariant(useRegexp_checkbox->isChecked()));
            //select just added item
            int index = 0;
            index =  filterCondition_combobox->findText(currenttext);
            QTextStream cout(stdout);
            cout << "selection comboBox_env: " + QString::number(index) << Qt::endl;
            if (index != -1)     // -1 for not found
                {

                    filterCondition_combobox->setCurrentIndex(index);
                    useRegexp_checkbox->setChecked(filterCondition_combobox->currentData().toBool());
                }
            else
                {
                    QTextStream cout(stdout);
                    cout << "index not found!!!" << Qt::endl;
                }

        }
    else if (testindex != -1 && filterCondition_combobox->itemData(testindex).toBool() != useRegexp_checkbox->isChecked())
        {
            filterCondition_combobox->setItemData(testindex, QVariant(useRegexp_checkbox->isChecked()));
        }
    updateFilters();

}

/* Slot on remove current filter button clicked
 * remove filter from combobox list and rewrite file with values
 */
void adbViewer::on_deleteFilter_toolbutton_clicked()
{
    //yes it's possible to remove by index, but I prefer behavior when it's deleted by text
    //so when you edit data you will delete exectly what you type or select
    QString currenttext = filterCondition_combobox->currentText();
    int index = 0;
    index =  filterCondition_combobox->findText(currenttext);
    QTextStream cout(stdout);
    cout << "selection comboBox_env: " + QString::number(index) << Qt::endl;
    if (index != -1)     // -1 for not found
        {

            filterCondition_combobox->removeItem(index);
        }
    else
        {
            QTextStream cout(stdout);
            cout << "index not found!!!" << Qt::endl;
        }
    updateFilters();

}

/* Function to update filters in file
 */
void adbViewer::updateFilters()
{
    QString saveItems = "";
    for (int i = 0; i < filterCondition_combobox->count(); i++)
        {
            saveItems = saveItems + filterCondition_combobox->itemText(i) + "," + ((filterCondition_combobox->itemData(i).toBool()) ? QString("true") : QString("false")) + "\n";
        }
    QTextStream cout(stdout);
    cout << saveItems << Qt::endl;
    emit RewriteFullFileSignal("filters_list", saveItems);
}

/* slot on filter combobox inex changed
 * read if regexp and set checkbox accordingly
*/
void adbViewer::on_filterCondition_combobox_currentIndexChanged(int index)
{
    QSettings s;
    s.setValue(filter_list_id, index);
    useRegexp_checkbox->setChecked(filterCondition_combobox->currentData().toBool());
}

/* Hide show filter section
 * yeah I know it would me much more smarter to put all elements onto some widget
 * but i've did as I did
 */
void adbViewer::on_showFilterSection_checkbox_clicked()
{

    if (showFilterSection_checkbox->isChecked())
        {
            logcatFiltered_plaintextedit->setVisible(false);
            filterCondition_combobox->setVisible(false);
            rememberFilter_toolbutton->setVisible(false);
            deleteFilter_toolbutton->setVisible(false);
            useRegexp_checkbox->setVisible(false);
            enableFilter_checkbox->setVisible(false);
            showFilterSection_checkbox->setText(tr("Show filter section"));

        }
    else
        {
            logcatFiltered_plaintextedit->setVisible(true);
            filterCondition_combobox->setVisible(true);
            rememberFilter_toolbutton->setVisible(true);
            deleteFilter_toolbutton->setVisible(true);
            useRegexp_checkbox->setVisible(true);
            enableFilter_checkbox->setVisible(true);
            showFilterSection_checkbox->setText(tr("Hide filter section"));
        }
}


/* I know it's little bit stupid but it does what I want
 * the first item appended to list is prefarable to launch
 */
QString adbViewer::whereAdbExists()
{
    QString returnpath = "";
    QTextStream cout(stdout);
    cout << "Choosing ADB path" << Qt::endl;
    QSettings s;
    if (s.contains("adbPath"))
        {
            returnpath = s.value("adbPath").toString();
            cout << "adb overided by settings: " << returnpath << Qt::endl;
            return returnpath;
        }
    QStringList adbPath = QStringList();
#ifdef Q_OS_MAC
    adbPath.append(qApp->applicationDirPath() + "/androidprocmon.app/Contents/MacOS/adb");
    adbPath.append(qApp->applicationDirPath() + "/adb");
    adbPath.append("./adb");
    adbPath.append("~/Library/Android/sdk/platform-tools/adb");
    adbPath.append("adb");
    foreach (const QString &path, adbPath)
        {
            if (QFile(path).exists())
                {
                    returnpath = path;
                    break;
                }
        }
#endif
#ifdef Q_OS_WIN
    adbPath.append(qApp->applicationDirPath() + "/adb.exe");
    adbPath.append("/adb.exe");
    foreach (const QString &path, adbPath)
        {
            if (QFile(path).exists())
                {
                    returnpath = path;
                    break;
                }
        }

#endif
#ifdef Q_OS_LINUX
    adbPath.append("./adb");
    adbPath.append(qApp->applicationDirPath() + "/adb");
    adbPath.append("/usr/bin/adb");
    adbPath.append("adb");
    foreach (const QString &path, adbPath)
        {
            if (QFile(path).exists())
                {
                    returnpath = path;
                    break;
                }
        }
#endif
    cout << "adb found: " << returnpath << Qt::endl;
    return returnpath;
}

void adbViewer::on_adbPath_changed()
{
    on_refreshDevices_toolbutton_clicked();
    execute_dock->setadbBinary(getadbBinary());
}

void adbViewer::getDeviceInfo(int)
{
    QTextStream cout(stdout);

    QString commandAndroidVersion = "-s " + devicesList_combobox->currentText() + " shell getprop ro.build.version.release";
    QString resultAndroidVersion;
    resultAndroidVersion = executeADBCommand(commandAndroidVersion).simplified();
    setandroidVersion(resultAndroidVersion);
    cout << resultAndroidVersion << Qt::endl;

    QString commandSDKVersion = "-s " + devicesList_combobox->currentText() + " shell getprop ro.build.version.sdk";
    QString resultSDKVersion;
    resultSDKVersion = executeADBCommand(commandSDKVersion).simplified();
    setandroidSDK(resultSDKVersion);
    cout << resultSDKVersion << Qt::endl;

    //find out top version
    //as far as I know there is three main tops that leads to such cases
    //1. old one (not sure what is origin maybe old toybox) android top with very limited functionality
    //2. busybox sometimes it can be by default usualy only inside customized firmwares
    //3. toybox with stupid bug in batch mode with no updating data it's version 7
    //4. toybox version 8 and greater where data updates fine
    // actually I haven't seen device with built in fixed new toybox...
    parsers::TopDetection topDetection = parsers::detectTop(devicesList_combobox->currentText(), resultSDKVersion, topCommand, [this](const QString &command) { return executeADBCommand(command); });
    QString resultTopVersion = topDetection.topVersion;
    topCommand = topDetection.topCommand;
    settopVersion(resultTopVersion);
    cout << resultTopVersion << Qt::endl;
    cout << topCommand << Qt::endl;
}

void adbViewer::on_androidSDKChanged(QString androidSDK)
{
    androidSDK_label->setText(androidSDK_label->text().split(":")[0] + ": " + androidSDK + " ");
}
void adbViewer::on_androidVersionChanged(QString androidVersion)
{
    androidVersion_label->setText(androidVersion_label->text().split(":")[0] + ": " + androidVersion + " ");
}
