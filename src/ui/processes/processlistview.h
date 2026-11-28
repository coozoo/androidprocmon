/* Author: Yuriy Kuzin
 * Process List section: processes of the device, right click to monitor one.
 */
#ifndef PROCESSLISTVIEW_H
#define PROCESSLISTVIEW_H

#include <QGroupBox>
#include <QLineEdit>
#include <QPushButton>
#include <QTableView>
#include "processlist.h"

class ProcessListView : public QGroupBox
{
    Q_OBJECT
public:
    ProcessListView(AdbClient *adbClient, const DeviceSession *deviceSession, QWidget *parent = nullptr);

    ProcessList *processList;
    QPushButton *refreshProcessList_pushbutton;
    QTableView *processList_tableview;
    QLineEdit *processListStatus_lineedit;

signals:
    //"Monitor Process" of the context menu: name of the selected process
    void monitorRequested(const QString &name);

public slots:
    void getProcesslist();

private slots:
    void ShowContextMenu_processList_tableview(const QPoint &pos);
};

#endif // PROCESSLISTVIEW_H
