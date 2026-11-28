/* Author: Yuriy Kuzin
 */
#include "processlistview.h"

#include <QGridLayout>
#include <QHeaderView>
#include <QMenu>
#include <QTextStream>

ProcessListView::ProcessListView(AdbClient *adbClient, const DeviceSession *deviceSession, QWidget *parent) : QGroupBox(parent)
{
    processList = new ProcessList(adbClient, deviceSession, this);

    //processlist section
    //lineedit to show errors
    processListStatus_lineedit = new QLineEdit();
    processListStatus_lineedit->setVisible(false);
    //table to store proceses returned by top
    processList_tableview = new QTableView();
    processList_tableview->setObjectName("processListTable");
    processList_tableview->verticalHeader()->setDefaultSectionSize(20);
    processList_tableview->setSelectionBehavior(QAbstractItemView::SelectRows);
    processList_tableview->setEditTriggers(QAbstractItemView::NoEditTriggers);
    processList_tableview->setSortingEnabled(true);
    processList_tableview->setModel(processList->model());

    processList_tableview->horizontalHeader()->setSectionsMovable(true);
    processList_tableview->horizontalHeader()->setDragEnabled(true);
    processList_tableview->horizontalHeader()->setDragDropMode(QAbstractItemView::InternalMove);
    processList_tableview->setContextMenuPolicy(Qt::CustomContextMenu);
    //button to get list of processes
    refreshProcessList_pushbutton = new QPushButton();
    refreshProcessList_pushbutton->setObjectName("processListRefreshButton");
    refreshProcessList_pushbutton->setText(tr("Refresh"));

    //list of process section composing
    QGridLayout *processlist_gridlayout = new QGridLayout();
    setLayout(processlist_gridlayout);
    processlist_gridlayout->addWidget(refreshProcessList_pushbutton, 0, 0);
    processlist_gridlayout->addWidget(processList_tableview, 1, 0);
    processlist_gridlayout->addWidget(processListStatus_lineedit, 2, 0);

    //refresh process list button connect
    connect(refreshProcessList_pushbutton, &QPushButton::clicked, this, &ProcessListView::getProcesslist);
    //right click and menu handler for process list table
    connect(processList_tableview, &QTableView::customContextMenuRequested, this, &ProcessListView::ShowContextMenu_processList_tableview);
}

/* Function to get process list by executing top command */
void ProcessListView::getProcesslist()
{
    processList_tableview->clearSelection();
    processList->refresh();
    processList_tableview->resizeColumnsToContents();
}

/* show custom menu when right click on process list table
 * monitor - will start dumpsys timer and top process to monitor and collect the data
 */
void ProcessListView::ShowContextMenu_processList_tableview(const QPoint &pos)
{
    QPoint globalPos = processList_tableview->mapToGlobal(pos);

    QMenu myMenu;
    QAction *monitor;
    monitor = myMenu.addAction("Monitor Process");

    QAction *selectedItem = myMenu.exec(globalPos);
    if (selectedItem == monitor)
        {
            int columnid = processList->headerIdByName("name");
            int rowid = processList_tableview->selectionModel()->currentIndex().row();
            QString name = processList_tableview->model()->index(rowid, columnid).data().toString();
            QTextStream cout(stdout);
            cout << name << Qt::endl;
            emit monitorRequested(name);
        }
}
