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

signals:
    //"Monitor Process" of the context menu: name of the selected process
    void monitorRequested(const QString &name);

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
};

#endif // PROCESSLISTVIEW_H
