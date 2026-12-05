/* Author: Yuriy Kuzin
 * Files tab: file activity (a folder watched, or the open files of one process), partitions, disk I/O, the apps
 * (their storage, installing an APK, uninstalling), the device's folders (Browse).
 */
#ifndef FILESVIEW_H
#define FILESVIEW_H

#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSortFilterProxyModel>
#include <QSpinBox>
#include <QStandardItemModel>
#include <QTabWidget>
#include <QTableView>
#include <QToolButton>
#include <QWidget>
#include "appactions.h"
#include "chartmanager.h"
#include "devicesession.h"
#include "diskiomonitor.h"
#include "fileactivitymonitor.h"
#include "filebrowserview.h"

class FilesView : public QWidget
{
    Q_OBJECT
public:
    FilesView(AdbClient *adbClient, const DeviceSession *deviceSession, QWidget *parent = nullptr);

    QTabWidget *tabs;
    //file activity
    FileActivityMonitor *activity;
    QComboBox *mode_combobox;
    QComboBox *target_combobox;
    QCheckBox *subfolders_checkbox;
    QSpinBox *interval_spinbox;
    QCheckBox *root_checkbox;
    QPushButton *start_pushbutton;
    QLineEdit *filter_lineedit;
    QCheckBox *noise_checkbox;
    QToolButton *clear_toolbutton;
    QToolButton *save_toolbutton;
    QLabel *status_label;
    QTableView *events_tableview;
    QTableView *openFiles_tableview;
    //partitions
    QPushButton *partitionsRefresh_pushbutton;
    QCheckBox *partitionsAll_checkbox;
    QTableView *partitions_tableview;
    QStandardItemModel *partitions_model;
    //disk I/O
    DiskIoMonitor *diskIo;
    QPushButton *diskStart_pushbutton;
    QSpinBox *diskInterval_spinbox;
    QCheckBox *diskLog_checkbox;
    QLabel *diskStatus_label;
    QTableView *disk_tableview;
    QScrollArea *diskCharts_scrollarea;
    chartManager *diskCharts() const { return charts; }
    //apps
    QPushButton *appsRefresh_pushbutton;
    QPushButton *appsInstall_pushbutton;
    QPushButton *appsRestore_pushbutton;
    QLineEdit *appsFilter_lineedit;
    QLabel *appsStatus_label;
    QLabel *appsSummary_label;
    AppInstaller *installer;
    QTableView *apps_tableview;
    QStandardItemModel *apps_model;
    //browse
    FileBrowserView *browser;

    void setSessionFolder(const QString &folder);
    void setChartRange(int seconds);
    void setChartFlow(bool flow);
    void setChartMoveZoom(bool on);

signals:
    void runningChanged(bool running);

public slots:
    //the open files of this process (from the process list), as root when asked
    void monitorProcess(const QString &name, bool asRoot);
    //what happens in this folder (and its subfolders), as root when asked
    void watchFolder(const QString &folder, bool asRoot);
    //the device's folders, at this one
    void browse(const QString &folder);
    //installs the APK on the device (adb install -r), the apps are read again after it
    void installApk(const QString &apk, bool allowDowngrade = false);
    //another device: what runs stops, what was read is read again when seen
    void deviceChanged(bool usable);
    //asks first (a box to tick); a part of the system is removed for the phone's user only
    void uninstallApp(const QString &package);
    //a system app uninstalled for the user back: the removed ones are listed to choose from
    void restoreSystemApp();

protected:
    void showEvent(QShowEvent *event) override;
    //APKs dropped on the apps' table
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QWidget *activityPage();
    QWidget *partitionsPage();
    QWidget *diskPage();
    QWidget *appsPage();
    void startStop();
    void updateMode();
    void refreshPartitions();
    void refreshApps();
    void chooseApk();
    void installFinished(const QString &apk, const AppActions::InstallResult &result);
    void appsMenu(const QPoint &pos);
    void saveEvents();
    //the tab shown reads what it shows when it is stale
    void readShownTab();

    AdbClient *adb;
    const DeviceSession *session;
    QString sessionFolder;
    QSortFilterProxyModel *eventsFilter;
    QSortFilterProxyModel *appsSort;
    chartManager *charts = nullptr;
    bool diskResizePending = true;
    int chartRange = 600;
    bool chartFlow = false;
    bool chartMoveZoom = false;
    bool usableDevice = false;
    bool partitionsStale = true;
    bool appsStale = true;
    //the apps the user installed (the rest is the system's), as the list was read last
    QSet<QString> userPackages;
    bool packagesKnown = false;
    //an answer for a device chosen before is dropped
    int partitionsRequest = 0;
    int appsRequest = 0;
};

#endif // FILESVIEW_H
