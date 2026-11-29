/* Author: Yuriy Kuzin
 * Process List section: processes of the device, right click to monitor one.
 */
#ifndef PROCESSLISTVIEW_H
#define PROCESSLISTVIEW_H

#include <QGroupBox>
#include <QCheckBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTableView>
#include "processlist.h"
#include "processsortfilter.h"

class ProcessListView : public QGroupBox
{
    Q_OBJECT
public:
    ProcessListView(AdbClient *adbClient, const DeviceSession *deviceSession, QWidget *parent = nullptr);

    ProcessList *processList;
    //sorting (numbers as numbers, by more than one column) and the filter, between the model and the table
    ProcessSortFilter *processSort;
    QPushButton *refreshProcessList_pushbutton;
    //auto-update: top again every few seconds, the table updated in place
    QCheckBox *autoRefresh_checkbox;
    QSpinBox *autoRefreshInterval_spinbox;
    QLineEdit *processFilter_lineedit;
    QLabel *processCount_label;
    QTableView *processList_tableview;
    QLineEdit *processListStatus_lineedit;

    //the menu's actions run as root (su)
    bool actionsAsRoot() const;

signals:
    //"Monitor Process" of the context menu: name of the selected process
    void monitorRequested(const QString &name);
    //"Open files...": the files the process has open, in the Files tab
    void openFilesRequested(const QString &name);
    //a menu action ended: what it did or why it didn't
    void actionDone(const QString &text, bool ok);

public slots:
    void getProcesslist();
    //another device (or adb): auto-update starts again for it
    void deviceChanged();

private slots:
    void ShowContextMenu_processList_tableview(const QPoint &pos);

private:
    //the model got data: sort, indicator, count; widths fit again when the columns are new
    void onUpdated(bool columnsChanged);
    void showSortIndicator();
    void showCount();
    //the sort keys, kept in the settings between runs
    void saveSortKeys() const;
    //a cell of the row under the menu, by its column's name
    QString cell(int row, const QString &column) const;
    //runs a command of the menu on the process, says how it went, and reads the list again
    void runAction(const QString &command, const QString &what);
    //system_server, zygote...: the device restarts when they end
    static bool isCritical(const QString &name);

    AdbClient *adb;
    const DeviceSession *session;
};

#endif // PROCESSLISTVIEW_H
