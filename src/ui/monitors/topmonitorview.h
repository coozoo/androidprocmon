/* Author: Yuriy Kuzin
 * Top Process Stat Log section: start/stop the top monitor of a process, its table.
 */
#ifndef TOPMONITORVIEW_H
#define TOPMONITORVIEW_H

#include <QCheckBox>
#include <QComboBox>
#include <QGroupBox>
#include <QLineEdit>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QSpinBox>
#include <QTableView>
#include <QToolButton>
#include "topmonitor.h"

class TopMonitorView : public QGroupBox
{
    Q_OBJECT
public:
    TopMonitorView(AdbClient *adbClient, const DeviceSession *deviceSession, QWidget *parent = nullptr);

    TopMonitor *monitor;
    QToolButton *processTopStatClear_toolbutton;
    QPushButton *processTopStatStartStop_pushbutton;
    QLineEdit *processTopStatFilter_lineedit;
    QTableView *processTopStat_tableview;
    //the table is sorted here: the model keeps the rows as they came, so the cap drops the top ones
    QSortFilterProxyModel *processTopStatSort;
    QCheckBox *processTopStatEnableLog_checkbox;
    //the charts' CPU as part of the whole device (toybox counts each core as 100%)
    QCheckBox *processTopStatNormalise_checkbox;
    QToolButton *processTopStatOpenFolder_toolbutton;
    QLineEdit *processTopStatStatus_lineedit;
    QSpinBox *processTopStatTimeout_spinbox;
    //several processes: which one the charts follow
    QComboBox *chartProcess_combobox;

signals:
    void runningChanged(bool running);
    //the charts follow another process: what they show is of the one before
    void chartProcessChanged();

public slots:
    //start when stopped, stop when running
    void on_processTopStatStartStop_pushbutton_clicked();
    //monitor this process; while a monitor runs, it is added (top starts again with it)
    void monitorProcess(const QString &name);

private slots:
    void clearProcessTopStat();
    void on_started();
    void on_processTopStat_closed(int reason);
    void on_rowAdded();

private:
    //the processes of the filter in the charts' list (hidden for one)
    void updateChartProcesses();
    //started again with these processes once top has stopped (monitorProcess while running)
    QString restartWith;
};

#endif // TOPMONITORVIEW_H
