/* Author: Yuriy Kuzin
 */
#include "processlistview.h"

#include <QApplication>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMenu>
#include <QSettings>
#include <QTextStream>

namespace {
//"NAME:a,%CPU:d"
const char kSortSetting[] = "processList/sort";
}

ProcessListView::ProcessListView(AdbClient *adbClient, const DeviceSession *deviceSession, QWidget *parent) : QGroupBox(parent)
{
    processList = new ProcessList(adbClient, deviceSession, this);
    processSort = new ProcessSortFilter(this);
    processSort->setSourceModel(processList->model());
    QList<ProcessSortFilter::SortKey> keys;
    const QStringList saved = QSettings().value(kSortSetting).toString().split(',', Qt::SkipEmptyParts);
    for (const QString &key : saved)
        {
            const int colon = key.lastIndexOf(':');
            if (colon > 0)
                {
                    keys.append({key.left(colon), key.mid(colon + 1) == "d" ? Qt::DescendingOrder : Qt::AscendingOrder});
                }
        }
    processSort->setSortKeys(keys);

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
    processList_tableview->setModel(processSort);

    QHeaderView *header = processList_tableview->horizontalHeader();
    header->setSectionsMovable(true);
    header->setDragEnabled(true);
    header->setDragDropMode(QAbstractItemView::InternalMove);
    //sorted by ProcessSortFilter: a click sorts by the column, Shift+click by one more
    header->setSectionsClickable(true);
    header->setSortIndicatorShown(true);
    header->setSortIndicator(-1, Qt::AscendingOrder);
    header->setToolTip(tr("Click to sort by the column, again for the other way round.\n"
                          "Shift+click (or Ctrl+click) to sort by one more column."));
    processList_tableview->setContextMenuPolicy(Qt::CustomContextMenu);
    //button to get list of processes
    refreshProcessList_pushbutton = new QPushButton();
    refreshProcessList_pushbutton->setObjectName("processListRefreshButton");
    refreshProcessList_pushbutton->setText(tr("Refresh"));
    processFilter_lineedit = new QLineEdit();
    processFilter_lineedit->setObjectName("processListFilterEdit");
    processFilter_lineedit->setPlaceholderText(tr("Filter: a name, user, PID..."));
    processFilter_lineedit->setToolTip(tr("Shows the processes where any column contains this text"));
    processFilter_lineedit->setClearButtonEnabled(true);
    processCount_label = new QLabel();
    processCount_label->setObjectName("processListCountLabel");

    //list of process section composing
    QGridLayout *processlist_gridlayout = new QGridLayout();
    setLayout(processlist_gridlayout);
    QHBoxLayout *top_layout = new QHBoxLayout();
    top_layout->addWidget(refreshProcessList_pushbutton);
    top_layout->addWidget(processFilter_lineedit, 1);
    top_layout->addWidget(processCount_label);
    processlist_gridlayout->addLayout(top_layout, 0, 0);
    processlist_gridlayout->addWidget(processList_tableview, 1, 0);
    processlist_gridlayout->addWidget(processListStatus_lineedit, 2, 0);

    //refresh process list button connect
    connect(refreshProcessList_pushbutton, &QPushButton::clicked, this, &ProcessListView::getProcesslist);
    connect(processFilter_lineedit, &QLineEdit::textChanged, this, [this](const QString &text)
    {
        processSort->setFilterFixedString(text.trimmed());
        showCount();
    });
    connect(header, &QHeaderView::sectionClicked, this, [this](int column)
    {
        const Qt::KeyboardModifiers modifiers = QApplication::keyboardModifiers();
        processSort->headerClicked(column, modifiers & (Qt::ShiftModifier | Qt::ControlModifier));
        showSortIndicator();
        saveSortKeys();
    });
    //right click and menu handler for process list table
    connect(processList_tableview, &QTableView::customContextMenuRequested, this, &ProcessListView::ShowContextMenu_processList_tableview);
}

/* Function to get process list by executing top command
 * the columns stay as they were (widths, places), the sort and the selected process too
 */
void ProcessListView::getProcesslist()
{
    QHeaderView *header = processList_tableview->horizontalHeader();
    const QStringList before = headerNames();
    const QByteArray layout = header->saveState();
    QString selectedPid;
    const QModelIndex current = processList_tableview->selectionModel()->currentIndex();
    const int pidColumn = processList->headerIdByName("pid");
    if (current.isValid() && pidColumn >= 0)
        {
            selectedPid = processSort->index(current.row(), pidColumn).data().toString();
        }
    processList_tableview->clearSelection();
    processList->refresh();
    processSort->applySort();
    if (!before.isEmpty() && headerNames() == before)
        {
            header->restoreState(layout);
        }
    else
        {
            processList_tableview->resizeColumnsToContents();
        }
    showSortIndicator();
    showCount();
    const int newPidColumn = processList->headerIdByName("pid");
    if (!selectedPid.isEmpty() && newPidColumn >= 0)
        {
            for (int row = 0; row < processSort->rowCount(); ++row)
                {
                    const QModelIndex index = processSort->index(row, newPidColumn);
                    if (index.data().toString() == selectedPid)
                        {
                            processList_tableview->selectRow(row);
                            processList_tableview->scrollTo(index);
                            break;
                        }
                }
        }
}

/* show custom menu when right click on process list table
 * monitor - will start dumpsys timer and top process to monitor and collect the data
 */
void ProcessListView::ShowContextMenu_processList_tableview(const QPoint &pos)
{
    QPoint globalPos = processList_tableview->viewport()->mapToGlobal(pos);

    QMenu myMenu;
    QAction *monitor;
    monitor = myMenu.addAction(tr("Monitor Process"));

    QAction *selectedItem = myMenu.exec(globalPos);
    if (selectedItem == monitor)
        {
            int columnid = processList->headerIdByName("name");
            int rowid = processList_tableview->selectionModel()->currentIndex().row();
            QString name = processSort->index(rowid, columnid).data().toString();
            QTextStream cout(stdout);
            cout << name << Qt::endl;
            emit monitorRequested(name);
        }
}

QStringList ProcessListView::headerNames() const
{
    QStringList names;
    const QAbstractItemModel *model = processList->model();
    for (int column = 0; column < model->columnCount(); ++column)
        {
            names << model->headerData(column, Qt::Horizontal).toString();
        }
    return names;
}

void ProcessListView::showSortIndicator()
{
    processList_tableview->horizontalHeader()->setSortIndicator(processSort->primaryColumn(), processSort->primaryOrder());
}

void ProcessListView::showCount()
{
    const int all = processList->model()->rowCount();
    const int shown = processSort->rowCount();
    processCount_label->setText(shown == all ? tr("Processes: %1").arg(all) : tr("Shown: %1 of %2").arg(shown).arg(all));
}

void ProcessListView::saveSortKeys() const
{
    QStringList keys;
    for (const ProcessSortFilter::SortKey &key : processSort->sortKeys())
        {
            keys << key.column + (key.order == Qt::DescendingOrder ? ":d" : ":a");
        }
    QSettings().setValue(kSortSetting, keys.join(','));
}
