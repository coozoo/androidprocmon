/* Author: Yuriy Kuzin
 */
#include "adbviewer.h"
#include "apmlog.h"
#include "wifidialog.h"


adbViewer::adbViewer(QWidget *parent) : QWidget(parent)
{
    QSettings s;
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
    cpuMonitorView = new CpuMonitorView(adb, &session, this);
    //until mainContainer puts it into its tab
    cpuMonitorView->hide();
    systemInfoView = new SystemInfoView(adb, &session, this);
    systemInfoView->hide();
    filesView = new FilesView(adb, &session, this);
    filesView->hide();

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
    refreshDevices_toolbutton->setToolTip(tr("Read the list of devices again (the monitors stop if their device is gone)"));
    refreshDevices_toolbutton->setText(tr("Refresh"));
    wifi_toolbutton = new QToolButton;
    wifi_toolbutton->setObjectName("wifiButton");
    wifi_toolbutton->setText(tr("Wi-Fi..."));
    wifi_toolbutton->setToolTip(tr("Connect a phone over Wi-Fi"));
    connect(wifi_toolbutton, &QToolButton::clicked, this, &adbViewer::openWifiDialog);
    //place devices combobox and refresh button to layout
    toolbar_hboxlayout->addWidget(devicesList_combobox);
    toolbar_hboxlayout->addWidget(androidVersion_label);
    toolbar_hboxlayout->addWidget(androidSDK_label);
    toolbar_hboxlayout->addWidget(refreshDevices_toolbutton);
    toolbar_hboxlayout->addWidget(wifi_toolbutton);
    screenCaptureView = new ScreenCaptureView(adb);
    toolbar_hboxlayout->addWidget(screenCaptureView);
    //add it to main layout
    main_gridlayout->addLayout(toolbar_hboxlayout, 0, 0);
    deviceStatus_label = new QLabel();
    deviceStatus_label->setObjectName("deviceStatusLabel");
    deviceStatus_label->setTextFormat(Qt::RichText);
    deviceStatus_label->setStyleSheet("QLabel { background-color : #fff3cd; color : black; padding: 1px 3px; }");
    //one line in the window's status bar (MainWindow moves it there): a long text is cut, whole in the tooltip
    deviceStatus_label->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    deviceStatus_label->setVisible(false);
    main_gridlayout->addWidget(deviceStatus_label, 1, 0);
    //and add toolbox to main layout
    main_gridlayout->addWidget(main_toolbox, 2, 0);
    connect(adb, &AdbClient::problem, this, &adbViewer::updateDeviceStatus);
    //plugged in and out: the list follows without Refresh
    deviceWatcher = new DeviceWatcher(this);
    connect(deviceWatcher, &DeviceWatcher::devicesChanged, this, [this](const QList<Adb::Device> &list) { showDevices(list, false); });



    QMainWindow *execute_mainwindow = new QMainWindow(this);
    execute_mainwindow->setAnimated(true);
    execute_mainwindow->setDockNestingEnabled(true);
    execute_mainwindow->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    execute_mainwindow->setMinimumHeight(200);
    execute_mainwindow->setMinimumWidth(150);
    execute_dock = new adbExecute(execute_mainwindow);
    views = {logcatView, processListView, topMonitorView, dumpsysMonitorView, cpuMonitorView, systemInfoView, filesView, execute_mainwindow};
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
    deviceWatcher->start(getadbBinary());

    connect(this, &adbViewer::adbPath_changed, this, &adbViewer::on_adbPath_changed);

}

/*everything should be killed hope I didn't miss something*/
adbViewer::~adbViewer()
{
    //the views hold adb and session: they go first. Some sit in mainContainer's tabs (not children here) and
    //may be gone already
    for (const QPointer<QWidget> &view : std::as_const(views))
        {
            delete view.data();
        }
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
    //without blocking the window: "devices -l" starts adb's server when none runs (seconds), a server that
    //hangs takes the whole timeout
    ++refreshesPending;
    adb->executeAsync("devices -l", this, [this](const QString &result)
    {
        --refreshesPending;
        qCDebug(lcAdb).noquote() << result;
        showDevices(Adb::parseDevices(result), true);
    });
}

void adbViewer::showDevices(const QList<Adb::Device> &list, bool askAgain)
{
    const Adb::Device before = currentDevice();
    const QString selected = devicesList_combobox->currentText();
    //the list is filled again: no device in between (which ran commands with an empty serial)
    QSignalBlocker blocker(devicesList_combobox);
    devicesList_combobox->clear();
    //every device, whatever its state: an unauthorized one tells what to do instead of hiding
    devices = list;
    for (const Adb::Device &device : std::as_const(devices))
        {
            //"unauthorized" and "authorizing" (the phone shows "Allow USB debugging?"): waiting for the user
            const Adb::Error error = Adb::fromState(device.state);
            const char *icon = device.isUsable() ? ":/images/green_connected.png"
                               : error.kind == Adb::ErrorKind::Unauthorized ? ":/images/orange_connecting.png"
                               : ":/images/red_disconnected.png";
            devicesList_combobox->addItem(QIcon(QPixmap(icon)), device.serial);
            const QString model = device.model().isEmpty() ? QString() : device.model() + "\n";
            const QString problem = Adb::describe(error);
            devicesList_combobox->setItemData(devicesList_combobox->count() - 1,
                                              model + device.state + (problem.isEmpty() ? QString() : "\n" + problem),
                                              Qt::ToolTipRole);
        }
    //the device chosen before when it is still there, else the one the monitors wait for
    int index = devicesList_combobox->findText(pendingChoice);
    if (index >= 0)
        {
            pendingChoice.clear();
        }
    else
        {
            index = devicesList_combobox->findText(selected);
        }
    if (index < 0 && !resumeSerial.isEmpty())
        {
            index = devicesList_combobox->findText(resumeSerial);
        }
    devicesList_combobox->setCurrentIndex(index < 0 ? 0 : index);
    blocker.unblock();
    const Adb::Device now = currentDevice();
    //the device itself asked again (version, top) only when it is another one, or changed its state
    if (askAgain || now.serial != before.serial || now.state != before.state)
        {
            emit devicesList_combobox->currentIndexChanged(devicesList_combobox->currentIndex());
        }
    setandroidDevice(devicesList_combobox->currentText());

    //the monitors watch one device: they stop when it is not the chosen one any more, or cannot be
    //used, and start again when it is back (Refresh used to toggle them: stopped ones with a filter started)
    if (before.isUsable() && (now.serial != before.serial || !now.isUsable()))
        {
            const bool top = topMonitorView->monitor->isRunning();
            const bool dumpsys = dumpsysMonitorView->monitor->isRunning();
            const bool cpu = cpuMonitorView->monitor->isRunning();
            if (top || dumpsys || cpu)
                {
                    resumeSerial = before.serial;
                    resumeTop = top;
                    resumeDumpsys = dumpsys;
                    resumeCpu = cpu;
                }
            stopMonitors();
        }
    else if (!resumeSerial.isEmpty() && now.serial == resumeSerial && now.isUsable())
        {
            resumeSerial.clear();
            if (resumeTop && !topMonitorView->monitor->isRunning())
                {
                    topMonitorView->on_processTopStatStartStop_pushbutton_clicked();
                }
            if (resumeDumpsys && !dumpsysMonitorView->monitor->isRunning())
                {
                    dumpsysMonitorView->on_processDumpsysStatStartStop_pushbutton_clicked();
                }
            if (resumeCpu && !cpuMonitorView->monitor->isRunning())
                {
                    cpuMonitorView->startStop();
                }
        }
    updateDeviceStatus();
    emit devicesListed();
}

void adbViewer::chooseWhenListed(const QString &serial)
{
    pendingChoice = serial;
    if (devicesList_combobox->findText(serial) >= 0)
        {
            showDevices(devices, false);
        }
}

void adbViewer::openWifiDialog()
{
    WifiDialog dialog(this, this);
    dialog.exec();
}

void adbViewer::stopMonitors()
{
    if (topMonitorView->monitor->isRunning())
        {
            topMonitorView->on_processTopStatStartStop_pushbutton_clicked();
        }
    if (dumpsysMonitorView->monitor->isRunning())
        {
            dumpsysMonitorView->on_processDumpsysStatStartStop_pushbutton_clicked();
        }
    if (cpuMonitorView->monitor->isRunning())
        {
            cpuMonitorView->startStop();
        }
}

Adb::Device adbViewer::currentDevice() const
{
    for (const Adb::Device &device : devices)
        {
            if (device.serial == devicesList_combobox->currentText())
                {
                    return device;
                }
        }
    return Adb::Device();
}

void adbViewer::updateDeviceStatus()
{
    QString text;
    const Adb::Device device = currentDevice();
    if (adb->lastProblem().isDeviceProblem())
        {
            text = Adb::describe(adb->lastProblem());
        }
    else if (devicesList_combobox->count() == 0)
        {
            text = tr("No device found: connect one with USB debugging on (Settings > Developer options), "
                      "or over Wi-Fi.");
        }
    else if (!device.serial.isEmpty() && !device.isUsable())
        {
            text = device.serial + ": " + Adb::describe(Adb::fromState(device.state));
        }
    if (!resumeSerial.isEmpty())
        {
            text += (text.isEmpty() ? QString() : " ") + tr("The monitors stopped with %1 and start again when it is back.").arg(resumeSerial);
        }
    deviceStatus_label->setText("<img src=\":/images/alert.png\" width=\"16\" height=\"16\"> " + text.toHtmlEscaped());
    deviceStatus_label->setToolTip(text);
    deviceStatus_label->setVisible(!text.isEmpty());
}

void adbViewer::askDevice(const QString &adbCommand, int generation, const std::function<void(const QString &)> &done)
{
    adb->executeAsync(adbCommand, this, [this, generation, done](const QString &result)
    {
        if (generation == deviceInfoGeneration)
            {
                done(result);
            }
    });
}

void adbViewer::on_adbPath_changed()
{
    on_refreshDevices_toolbutton_clicked();
    deviceWatcher->start(getadbBinary());
    execute_dock->setadbBinary(getadbBinary());
}

void adbViewer::getDeviceInfo(int)
{
    updateDeviceStatus();
    //the questions of a device chosen before are answered for nothing now
    const int generation = ++deviceInfoGeneration;
    //nothing to ask a device that is not there, or does not answer (unauthorized, offline...)
    if (!currentDevice().isUsable())
        {
            setandroidVersion("-");
            setandroidSDK("-");
            processListView->deviceChanged();
            systemInfoView->deviceChanged(false);
            filesView->deviceChanged(false);
            screenCaptureView->deviceChanged(devicesList_combobox->currentText(), false);
            deviceInfoDone = generation;
            return;
        }

    //one after the other without blocking the window (a device that hangs took it up to a minute)
    const QString serial = devicesList_combobox->currentText();
    askDevice("-s " + serial + " shell getprop ro.build.version.release", generation, [this, serial, generation](const QString &version)
    {
        setandroidVersion(version.simplified());
        qCInfo(lcAdb).noquote() << "Android:" << androidVersion;
        askDevice("-s " + serial + " shell getprop ro.build.version.sdk", generation, [this, serial, generation](const QString &sdk)
        {
            setandroidSDK(sdk.simplified());
            qCInfo(lcAdb).noquote() << "SDK:" << androidSDK;
            detectTopOf(serial, androidSDK, generation, {});
        });
    });
}

void adbViewer::detectTopOf(const QString &serial, const QString &sdk, int generation, const QHash<QString, QString> &answers)
{
    //find out top version
    //as far as I know there is three main tops that leads to such cases
    //1. old one (not sure what is origin maybe old toybox) android top with very limited functionality
    //2. busybox sometimes it can be by default usualy only inside customized firmwares
    //3. toybox with stupid bug in batch mode with no updating data it's version 7
    //4. toybox version 8 and greater where data updates fine
    // actually I haven't seen device with built in fixed new toybox...
    QString missing;
    const parsers::TopDetection topDetection = parsers::detectTop(serial, sdk, session.topCommand, [&answers, &missing](const QString &command)
    {
        if (!answers.contains(command) && missing.isEmpty())
            {
                missing = command;
            }
        return answers.value(command);
    });
    if (!missing.isEmpty())
        {
            askDevice(missing, generation, [this, serial, sdk, generation, answers, missing](const QString &result)
            {
                QHash<QString, QString> more = answers;
                more.insert(missing, result);
                detectTopOf(serial, sdk, generation, more);
            });
            return;
        }
    QString resultTopVersion = topDetection.topVersion;
    session.topCommand = topDetection.topCommand;
    settopVersion(resultTopVersion);
    qCInfo(lcAdb).noquote() << "top:" << resultTopVersion;
    qCInfo(lcAdb).noquote() << "top command:" << session.topCommand;
    //the process list's auto-update follows the device
    processListView->deviceChanged();
    systemInfoView->deviceChanged(true);
    filesView->deviceChanged(true);
    screenCaptureView->deviceChanged(serial, true);
    deviceInfoDone = generation;
}

void adbViewer::on_androidSDKChanged(QString androidSDK)
{
    androidSDK_label->setText(androidSDK_label->text().split(":")[0] + ": " + androidSDK + " ");
}
void adbViewer::on_androidVersionChanged(QString androidVersion)
{
    androidVersion_label->setText(androidVersion_label->text().split(":")[0] + ": " + androidVersion + " ");
}
