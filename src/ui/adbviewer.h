/* Author: Yuriy Kuzin
 * The adb sections in a toolbox, under the device list:
 * - logcat with regexp posibility (LogcatView);
 * - execute shell commands using adb (adbExecute);
 * - get Process list and select one for monitoring (ProcessListView);
 * - monitor process CPU memory... using top (TopMonitorView);
 * - monitor process java memory, sql, views.. using dumpsys (DumpsysMonitorView);
 * Here: the device list and what connects the sections.
 */
#ifndef ADBVIEWER_H
#define ADBVIEWER_H

#include <QPointer>
#include <QApplication>
#include <QMainWindow>
#include <QObject>
#include <QMap>
#include <QHash>
#include <functional>
#include <QDateTime>
#include <QWidget>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QProcess>
#include <QRegularExpression>
#include <QPlainTextEdit>
#include <QLineEdit>
#include <QToolBox>
#include <QComboBox>
#include <QLabel>
#include <QToolButton>
#include <QPushButton>
#include <QCheckBox>
#include <QDebug>
#include <QTableView>
#include <QStandardItemModel>
#include <QHeaderView>
#include <QLineEdit>
#include <QScrollBar>
#include <QSizePolicy>
#include <QMenu>
#include <QDir>
#include <QFile>
#include <QTimer>
#include <QStringList>
#include <QSpinBox>
#include <QCompleter>
#include <QStringListModel>
#include <QSpacerItem>
#include <QSettings>
#include "qplaintexteditcursor.h"
#include "adbexecute.h"
#include "logcatview.h"
#include "processlistview.h"
#include "topmonitorview.h"
#include "dumpsysmonitorview.h"
#include "cpumonitorview.h"
#include "systeminfoview.h"
#include "filesview.h"
#include "screencaptureview.h"
#include "devicesession.h"
#include "parsers.h"
#include "adbclient.h"
#include "devicewatcher.h"
#include "apppaths.h"
#include "textfile.h"

class adbViewer : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(QString strDateTimeFile
           READ getstrDateTimeFile
           WRITE setstrDateTimeFile
        )
    Q_PROPERTY(QString adbBinary
           READ getadbBinary
           WRITE setadbBinary
           NOTIFY adbPath_changed
        )
    Q_PROPERTY(QString androidDevice
           READ getandroidDevice
           WRITE setandroidDevice
           NOTIFY androidDeviceChanged
        )
    Q_PROPERTY(QString androidSDK
           READ getandroidSDK
           WRITE setandroidSDK
           NOTIFY androidSDKChanged
        )
    Q_PROPERTY(QString androidVersion
           READ getandroidVersion
           WRITE setandroidVersion
           NOTIFY androidVersionChanged
        )
    Q_PROPERTY(QString topVersion
           READ gettopVersion
           WRITE settopVersion
           NOTIFY topVersionChanged
        )
public:
    //the device chosen in the list; a default one when none
    Adb::Device currentDevice() const;
    //the devices adb listed last, in every state
    QList<Adb::Device> deviceList() const { return devices; }
    AdbClient *adbClient() const { return adb; }
    //serial is chosen in the list as soon as it is listed (a device just connected over Wi-Fi)
    void chooseWhenListed(const QString &serial);
    //Connect over Wi-Fi (pairing, or switching over from USB)
    void openWifiDialog();
    explicit adbViewer(QWidget *parent);
    ~adbViewer();

    QGridLayout *main_gridlayout;
    QToolBox *main_toolbox;
    QToolButton *refreshDevices_toolbutton;
    QToolButton *wifi_toolbutton;
    QHBoxLayout *toolbar_hboxlayout;

    LogcatView *logcatView;
    adbExecute *execute_dock;
    ProcessListView *processListView;
    TopMonitorView *topMonitorView;
    DumpsysMonitorView *dumpsysMonitorView;
    //shown in a tab of its own (mainContainer), next to the charts
    CpuMonitorView *cpuMonitorView;
    //the Device tab (mainContainer)
    SystemInfoView *systemInfoView;
    //the Files tab (mainContainer)
    FilesView *filesView;
    //screenshot and screen recording, next to the device list
    ScreenCaptureView *screenCaptureView;

    QComboBox *devicesList_combobox;
    QLabel *androidVersion_label;
    QLabel *androidSDK_label;
    //what is wrong with adb or the device, and what to do (hidden while all is well)
    QLabel *deviceStatus_label;

    //the device list or the chosen device's version and top still asked (adb answers without blocking the window)
    bool isAskingDevice() const { return refreshesPending > 0 || deviceInfoDone != deviceInfoGeneration; }

    //string with datetime it used to be folder name of the csv logs
    void setstrDateTimeFile(QString m_strDateTimeFile)
    {
        strDateTimeFile = m_strDateTimeFile;
        topMonitorView->monitor->setSessionFolder(strDateTimeFile);
        logcatView->setSessionFolder(strDateTimeFile);
        execute_dock->setSessionFolder(strDateTimeFile);
        dumpsysMonitorView->monitor->setSessionFolder(strDateTimeFile);
        cpuMonitorView->monitor->setSessionFolder(strDateTimeFile);
        systemInfoView->setSessionFolder(strDateTimeFile);
        filesView->setSessionFolder(strDateTimeFile);
        screenCaptureView->setSessionFolder(strDateTimeFile);
    }
    QString getstrDateTimeFile() const
    { return strDateTimeFile; }

    void setadbBinary(QString m_adbBinary)
    {
        adb->setBinary(m_adbBinary);
        emit adbPath_changed();
    }
    QString getadbBinary() const
    { return adb->binary(); }

    void setandroidDevice(QString m_androidDevice)
    {
        androidDevice = m_androidDevice;
        emit androidDeviceChanged(androidDevice);
    }
    QString getandroidDevice() const
    { return androidDevice; }

    void setandroidSDK(QString m_androidSDK)
    {
        androidSDK = m_androidSDK;
        emit androidSDKChanged(androidSDK);
    }
    QString getandroidSDK() const
    { return androidSDK; }

    void setandroidVersion(QString m_androidVersion)
    {
        androidVersion = m_androidVersion;
        emit androidVersionChanged(androidVersion);
    }
    QString getandroidVersion() const
    { return androidVersion; }

    void settopVersion(QString m_topVersion)
    {
        session.topVersion = m_topVersion;
        emit topVersionChanged(session.topVersion);
    }
    QString gettopVersion() const
    { return session.topVersion; }

private:
    AdbClient *adb;
    DeviceSession session;
    //everything holding adb or session, deleted before them
    QList<QPointer<QWidget>> views;
    QString strDateTimeFile;
    QString androidDevice;
    QString androidSDK="";
    QString androidVersion="";
    //the devices adb listed last, in every state
    QList<Adb::Device> devices;
    //deviceStatus_label from adb's last problem, the device's state, or no device at all
    void updateDeviceStatus();
    //top and dumpsys monitors stopped (when running)
    void stopMonitors();
    //the list of devices shown (from Refresh or the watcher); askAgain - the chosen device asked
    //again (version, top) even when it did not change
    void showDevices(const QList<Adb::Device> &list, bool askAgain);
    DeviceWatcher *deviceWatcher;
    //the monitors that stopped when their device went away, to start again when it is back
    QString resumeSerial;
    bool resumeTop = false;
    bool resumeDumpsys = false;
    bool resumeCpu = false;
    //chooseWhenListed's device
    QString pendingChoice;
    //"devices -l" sent, not answered yet
    int refreshesPending = 0;
    //getDeviceInfo's questions: each device change a new generation, the answers of an older one are dropped
    int deviceInfoGeneration = 0;
    int deviceInfoDone = 0;
    //command to the chosen device; done gets the answer unless another device was chosen meanwhile
    void askDevice(const QString &adbCommand, int generation, const std::function<void(const QString &)> &done);
    //parsers::detectTop with the device's answers so far: the command it still needs is asked, then again
    void detectTopOf(const QString &serial, const QString &sdk, int generation, const QHash<QString, QString> &answers);

signals:
    void processTopStatNewData(QString headersList,QString dataList);
    void processDumpsysStatNewData(QString headersList,QString dataList);
    void androidDeviceChanged(QString strAndroidDevice);
    void androidSDKChanged(QString androidSDK);
    void androidVersionChanged(QString androidVersion);
    void topVersionChanged(QString topVersion);
    void adbPath_changed();
    //the list of devices was shown again (Refresh or the watcher)
    void devicesListed();

private slots:
    void on_refreshDevices_toolbutton_clicked();
    void on_devicesList_combobox_currentIndexChanged(int);
    void on_processTopStatTimeout_spinbox_valueChanged(int value);
    void on_processDumpsysStatTimeout_spinbox_valueChanged(int value);
    void on_adbPath_changed();
    void on_androidSDKChanged(QString androidSDK);
    void on_androidVersionChanged(QString androidVersion);
    void getDeviceInfo(int);

};

#endif // ADBVIEWER_H
