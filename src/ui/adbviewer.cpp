/* Author: Yuriy Kuzin
 */
#include "adbviewer.h"


adbViewer::adbViewer(QWidget *parent) : QWidget(parent)
{
    QSettings s;
    QTextStream cout(stdout);
    adb = new AdbClient(this);
    adb->setBinary(AdbClient::locate());

    //toolbox to place each section inside and layout for it
    main_gridlayout = new QGridLayout();
    main_toolbox = new QToolBox();

    //sections, each with its own widgets
    logcatView = new LogcatView(adb);
    processListView = new ProcessListView(adb, &session);
    topMonitorView = new TopMonitorView(adb, &session);
    dumpsysMonitorView = new DumpsysMonitorView(adb, &session);

    //the two monitors share one timeout
    connect(topMonitorView->processTopStatTimeout_spinbox, &QSpinBox::valueChanged, this, &adbViewer::on_processTopStatTimeout_spinbox_valueChanged);
    connect(dumpsysMonitorView->processDumpsysStatTimeout_spinbox, &QSpinBox::valueChanged, this, &adbViewer::on_processDumpsysStatTimeout_spinbox_valueChanged);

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



    QMainWindow *execute_mainwindow = new QMainWindow(this);
    execute_mainwindow->setAnimated(true);
    execute_mainwindow->setDockNestingEnabled(true);
    execute_mainwindow->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    execute_mainwindow->setMinimumHeight(200);
    execute_mainwindow->setMinimumWidth(150);
    execute_dock = new adbExecute(execute_mainwindow);
    execute_dock->setadbBinary(getadbBinary());
    connect(this, &adbViewer::androidDeviceChanged, execute_dock, &adbExecute::on_androidDeviceChanged);


    //place all composed sections onto tollboxes
    //0
    main_toolbox->addItem(logcatView, tr("Logcat"));
    main_toolbox->setItemIcon(0, QIcon(QPixmap(":/images/notepad.png")));
    //1
    main_toolbox->addItem(execute_mainwindow, tr("Execute"));
    main_toolbox->setItemIcon(1, QIcon(QPixmap(":/images/execute.png")));
    //2
    main_toolbox->addItem(processListView, tr("Process List"));
    main_toolbox->setItemIcon(2, QIcon(QPixmap(":/images/tree.png")));
    //3
    main_toolbox->addItem(topMonitorView, tr("Top Process Stat Log"));
    main_toolbox->setItemIcon(3, QIcon(QPixmap(":/images/right.png")));
    //4
    main_toolbox->addItem(dumpsysMonitorView, tr("Dumpsys Proc meminfo"));
    main_toolbox->setItemIcon(4, QIcon(QPixmap(":/images/right.png")));
    //5
    //main_toolbox->addItem(execute_mainwindow,"test");
    //main_toolbox->setItemIcon(5,QIcon(QPixmap(":/images/execute.png")));




    parent->setLayout(main_gridlayout);

    //green arrow on the monitor sections while they run
    connect(topMonitorView, &TopMonitorView::runningChanged, this, [this](bool running) {
        main_toolbox->setItemIcon(3, QIcon(QPixmap(running ? ":/images/right_green.png" : ":/images/right.png")));
    });
    connect(dumpsysMonitorView, &DumpsysMonitorView::runningChanged, this, [this](bool running) {
        main_toolbox->setItemIcon(4, QIcon(QPixmap(running ? ":/images/right_green.png" : ":/images/right.png")));
    });
    //data of the monitors for the charts
    connect(topMonitorView->monitor, &TopMonitor::newData, this, &adbViewer::processTopStatNewData);
    connect(dumpsysMonitorView->monitor, &DumpsysMonitor::newData, this, &adbViewer::processDumpsysStatNewData);
    //"Monitor Process" in the process list starts both monitors
    connect(processListView, &ProcessListView::monitorRequested, topMonitorView, &TopMonitorView::monitorProcess);
    connect(processListView, &ProcessListView::monitorRequested, dumpsysMonitorView, &DumpsysMonitorView::monitorProcess);

    //change refresh devices connections
    connect(refreshDevices_toolbutton, &QToolButton::clicked, this, &adbViewer::on_refreshDevices_toolbutton_clicked);
    connect(devicesList_combobox, &QComboBox::currentIndexChanged, this, &adbViewer::on_devicesList_combobox_currentIndexChanged);
    connect(devicesList_combobox, &QComboBox::currentIndexChanged, this, &adbViewer::getDeviceInfo);

    //update list of devices after app start
    on_refreshDevices_toolbutton_clicked();

    connect(this, &adbViewer::adbPath_changed, this, &adbViewer::on_adbPath_changed);

}

/*everything should be killed hope I didn't miss something*/
adbViewer::~adbViewer()
{
}

/*connect top spinbox timeout to dumpsys*/
void adbViewer::on_processTopStatTimeout_spinbox_valueChanged(int value)
{
    dumpsysMonitorView->processDumpsysStatTimeout_spinbox->setValue(value);
}

/*connect dumpsys spinbox timeout to top*/
void adbViewer::on_processDumpsysStatTimeout_spinbox_valueChanged(int value)
{
    topMonitorView->processTopStatTimeout_spinbox->setValue(value);
}

/* Slot on devices list current index changed
 * the sections get the new device
 * and restart logcat process if checkbox activted
 */
void adbViewer::on_devicesList_combobox_currentIndexChanged(int)
{
    session.serial = devicesList_combobox->currentText();
    logcatView->deviceChanged(devicesList_combobox->currentText());
    setandroidDevice(this->devicesList_combobox->currentText());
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
    dumpsysMonitorView->on_processDumpsysStatStartStop_pushbutton_clicked();
    topMonitorView->on_processTopStatStartStop_pushbutton_clicked();

}

/* function useful to execute small adb commands in short time
 * execute any adb command and wait for result to return it
 */
QString adbViewer::executeADBCommand(QString adbCommand)
{
    return adb->execute(adbCommand);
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
    parsers::TopDetection topDetection = parsers::detectTop(devicesList_combobox->currentText(), resultSDKVersion, session.topCommand, [this](const QString &command) { return executeADBCommand(command); });
    QString resultTopVersion = topDetection.topVersion;
    session.topCommand = topDetection.topCommand;
    settopVersion(resultTopVersion);
    cout << resultTopVersion << Qt::endl;
    cout << session.topCommand << Qt::endl;
    //the process list's auto-update follows the device
    processListView->deviceChanged();
}

void adbViewer::on_androidSDKChanged(QString androidSDK)
{
    androidSDK_label->setText(androidSDK_label->text().split(":")[0] + ": " + androidSDK + " ");
}
void adbViewer::on_androidVersionChanged(QString androidVersion)
{
    androidVersion_label->setText(androidVersion_label->text().split(":")[0] + ": " + androidVersion + " ");
}
