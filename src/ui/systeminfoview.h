/* Author: Yuriy Kuzin
 * Device tab: what the device is (model, Android, CPU, memory, battery, display, network, storage),
 * read when the tab is shown for a device (or on Refresh); copy, save as text or json.
 */
#ifndef SYSTEMINFOVIEW_H
#define SYSTEMINFOVIEW_H

#include <QLabel>
#include <QPushButton>
#include <QToolButton>
#include <QTreeWidget>
#include <QWidget>
#include "adbclient.h"
#include "devicesession.h"
#include "systeminfo.h"

class SystemInfoView : public QWidget
{
    Q_OBJECT
public:
    SystemInfoView(AdbClient *adbClient, const DeviceSession *deviceSession, QWidget *parent = nullptr);

    QPushButton *refresh_pushbutton;
    QToolButton *copy_toolbutton;
    QToolButton *saveText_toolbutton;
    QToolButton *saveJson_toolbutton;
    QLabel *status_label;
    QTreeWidget *info_treewidget;

    void setSessionFolder(const QString &folder) { sessionFolder = folder; }
    QList<SystemInfo::Section> sections() const { return shown; }

public slots:
    void refresh();
    //another device chosen (usable: it answers): read again when the tab is seen
    void deviceChanged(bool usable);

protected:
    void showEvent(QShowEvent *event) override;

private:
    void showSections(const QList<SystemInfo::Section> &sections);
    void save(bool json);

    AdbClient *adb;
    const DeviceSession *session;
    QString sessionFolder;
    QList<SystemInfo::Section> shown;
    bool stale = true;
    bool usableDevice = false;
    //an answer of a device chosen before is dropped
    int request = 0;
};

#endif // SYSTEMINFOVIEW_H
