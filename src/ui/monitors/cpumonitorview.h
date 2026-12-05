/* Author: Yuriy Kuzin
 * CPU tab: start/stop the CPU monitor, the cores (load, frequency, governor), the temperatures and their charts.
 */
#ifndef CPUMONITORVIEW_H
#define CPUMONITORVIEW_H

#include <QCheckBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QTableView>
#include <QToolButton>
#include <QWidget>
#include "chartmanager.h"
#include "cpumonitor.h"

class CpuMonitorView : public QWidget
{
    Q_OBJECT
public:
    CpuMonitorView(AdbClient *adbClient, const DeviceSession *deviceSession, QWidget *parent = nullptr);

    CpuMonitor *monitor;
    QPushButton *startStop_pushbutton;
    QSpinBox *interval_spinbox;
    QCheckBox *log_checkbox;
    QToolButton *openFolder_toolbutton;
    QLabel *status_label;
    QTableView *cores_tableview;
    QTableView *thermal_tableview;
    QLabel *thermal_label;
    QScrollArea *charts_scrollarea;
    //made again when the cores or sensors change (another device): null before the first round
    chartManager *charts() const { return cpuCharts; }

    //the chart toolbar of the window: kept for the charts made later too
    void setChartRange(int seconds);
    void setChartFlow(bool flow);
    void setChartMoveZoom(bool on);

signals:
    void runningChanged(bool running);

public slots:
    void startStop();

private:
    void makeCharts(const QString &rules);

    chartManager *cpuCharts = nullptr;
    //the table's widths are fitted again (other cores)
    bool resizePending = true;
    int chartRange = 600;
    bool chartFlow = false;
    bool chartMoveZoom = false;
};

#endif // CPUMONITORVIEW_H
