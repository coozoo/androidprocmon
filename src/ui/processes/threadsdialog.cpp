/* Author: Yuriy Kuzin
 */
#include "threadsdialog.h"

#include <QCloseEvent>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QVBoxLayout>

namespace {
const int kCpuColumn = 3;
}

ThreadsDialog::ThreadsDialog(AdbClient *adbClient, const QString &serial, qint64 pid, const QString &name, QWidget *parent)
    : QDialog(parent), serial(serial), pid(pid)
{
    setObjectName("threadsDialog");
    setAttribute(Qt::WA_DeleteOnClose);
    setWindowTitle(tr("Threads of %1 (%2)").arg(name, QString::number(pid)));
    resize(640, 480);
    monitor = new ThreadMonitor(adbClient, this);
    sort = new QSortFilterProxyModel(this);
    sort->setSourceModel(monitor->model());
    sort->setSortRole(Qt::DisplayRole);

    interval_spinbox = new QSpinBox();
    interval_spinbox->setObjectName("threadsIntervalSpin");
    interval_spinbox->setRange(1, 60);
    interval_spinbox->setValue(2);
    interval_spinbox->setSuffix(tr(" s"));
    interval_spinbox->setToolTip(tr("How often"));
    status_label = new QLabel(tr("Reading the threads..."));
    status_label->setObjectName("threadsStatusLabel");
    threads_tableview = new QTableView();
    threads_tableview->setObjectName("threadsTable");
    threads_tableview->setModel(sort);
    threads_tableview->setSortingEnabled(true);
    threads_tableview->sortByColumn(kCpuColumn, Qt::DescendingOrder);
    threads_tableview->verticalHeader()->setVisible(false);
    threads_tableview->verticalHeader()->setDefaultSectionSize(20);
    threads_tableview->setSelectionBehavior(QAbstractItemView::SelectRows);
    threads_tableview->setEditTriggers(QAbstractItemView::NoEditTriggers);
    threads_tableview->horizontalHeader()->setStretchLastSection(true);
    threads_tableview->model()->setHeaderData(kCpuColumn, Qt::Horizontal,
                                              tr("100% is one core busy (as top's %CPU)"), Qt::ToolTipRole);

    auto *toolbar = new QHBoxLayout();
    toolbar->addWidget(status_label, 1);
    toolbar->addWidget(interval_spinbox);
    auto *layout = new QVBoxLayout(this);
    layout->addLayout(toolbar);
    layout->addWidget(threads_tableview);

    connect(interval_spinbox, &QSpinBox::valueChanged, this, [this](int seconds)
    {
        monitor->start(this->serial, this->pid, seconds);
    });
    connect(monitor, &ThreadMonitor::updated, this, [this]()
    {
        //the process: its threads together, up to 100% for each core
        double total = 0;
        bool known = false;
        const QStandardItemModel *threads = monitor->model();
        for (int row = 0; row < threads->rowCount(); ++row)
            {
                const QVariant cpu = threads->index(row, kCpuColumn).data();
                if (cpu.isValid())
                    {
                        total += cpu.toDouble();
                        known = true;
                    }
            }
        const QString count = tr("%n thread(s)", "", threads->rowCount());
        status_label->setText(known ? tr("%1; the process: %2% (%3 cores) in the last %4 s")
                                          .arg(count)
                                          .arg(total, 0, 'f', 1)
                                          .arg(total / 100.0, 0, 'f', 2)
                                          .arg(interval_spinbox->value())
                                    : count);
        if (threads_tableview->horizontalHeader()->sectionSize(1) < 40)
            {
                threads_tableview->resizeColumnsToContents();
            }
    });
    connect(monitor, &ThreadMonitor::stopped, this, [this](const QString &why)
    {
        if (!why.isEmpty())
            {
                status_label->setText(tr("Stopped: %1").arg(why));
            }
    });
    monitor->start(serial, pid, interval_spinbox->value());
}

void ThreadsDialog::closeEvent(QCloseEvent *event)
{
    monitor->stop();
    event->accept();
}
