/* Author: Yuriy Kuzin
 * Top Process Stat Log section: start/stop the top monitor of a process, its table.
 */
#ifndef TOPMONITORVIEW_H
#define TOPMONITORVIEW_H

#include <QCheckBox>
#include <QGroupBox>
#include <QLineEdit>
#include <QPushButton>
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
    QCheckBox *processTopStatEnableLog_checkbox;
    //the charts' CPU as part of the whole device (toybox counts each core as 100%)
    QCheckBox *processTopStatNormalise_checkbox;
    QToolButton *processTopStatOpenFolder_toolbutton;
    QLineEdit *processTopStatStatus_lineedit;
    QSpinBox *processTopStatTimeout_spinbox;

signals:
    void runningChanged(bool running);

public slots:
    //start when stopped, stop when running
    void on_processTopStatStartStop_pushbutton_clicked();
    //monitor this process unless a monitor runs already
    void monitorProcess(const QString &name);

private slots:
    void clearProcessTopStat();
    void on_started();
    void on_processTopStat_closed(int reason);
    void on_rowAdded();
};

#endif // TOPMONITORVIEW_H
