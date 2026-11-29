/* Author: Yuriy Kuzin
 * Threads of one process, updated every few seconds: which thread uses the CPU.
 */
#ifndef THREADSDIALOG_H
#define THREADSDIALOG_H

#include <QDialog>
#include <QLabel>
#include <QSortFilterProxyModel>
#include <QSpinBox>
#include <QTableView>
#include "threadmonitor.h"

class ThreadsDialog : public QDialog
{
    Q_OBJECT
public:
    ThreadsDialog(AdbClient *adbClient, const QString &serial, qint64 pid, const QString &name, QWidget *parent = nullptr);

    ThreadMonitor *monitor;
    QSpinBox *interval_spinbox;
    QTableView *threads_tableview;
    QLabel *status_label;

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    QSortFilterProxyModel *sort;
    QString serial;
    qint64 pid;
};

#endif // THREADSDIALOG_H
