/* Author: Yuriy Kuzin
 * Dumpsys Proc meminfo section: start/stop the dumpsys monitor of an app, its table.
 */
#ifndef DUMPSYSMONITORVIEW_H
#define DUMPSYSMONITORVIEW_H

#include <QCheckBox>
#include <QGroupBox>
#include <QLineEdit>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QSpinBox>
#include <QTableView>
#include <QToolButton>
#include "dumpsysmonitor.h"

class DumpsysMonitorView : public QGroupBox
{
    Q_OBJECT
public:
    DumpsysMonitorView(AdbClient *adbClient, const DeviceSession *deviceSession, QWidget *parent = nullptr);

    DumpsysMonitor *monitor;
    QToolButton *processDumpsysStatClear_toolbutton;
    QPushButton *processDumpsysStatStartStop_pushbutton;
    QLineEdit *processDumpsysStatFilter_lineedit;
    QTableView *processDumpsysStat_tableview;
    //the table is sorted here: the model keeps the rows as they came, so the cap drops the top ones
    QSortFilterProxyModel *processDumpsysStatSort;
    QCheckBox *processDumpsysStatEnableLog_checkbox;
    QToolButton *processDumpsysStatOpenFolder_toolbutton;
    QLineEdit *processDumpsysStatStatus_lineedit;
    QSpinBox *processDumpsysStatTimeout_spinbox;

signals:
    void runningChanged(bool running);

public slots:
    //start when stopped, stop when running
    void on_processDumpsysStatStartStop_pushbutton_clicked();
    //monitor this app unless a monitor runs already
    void monitorProcess(const QString &name);

private slots:
    void clearProcessDumpsysStat();
    void on_dumpsysProcStarted();
    void on_dumpsysProcStopped();
    void on_rowAdded();
};

#endif // DUMPSYSMONITORVIEW_H
