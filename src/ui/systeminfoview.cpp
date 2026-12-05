/* Author: Yuriy Kuzin
 */
#include "systeminfoview.h"

#include <QApplication>
#include <QClipboard>
#include <QDateTime>
#include <QDir>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonDocument>
#include <QMenu>
#include <QRegularExpression>
#include <QTime>
#include <QVBoxLayout>
#include "apppaths.h"
#include "savedtoast.h"
#include "textfile.h"

namespace {
//dumpsys can be slow on a busy device
const int kTimeoutMs = 30000;

QString translated(const QString &english)
{
    return QCoreApplication::translate("SystemInfo", english.toLatin1().constData());
}
}

SystemInfoView::SystemInfoView(AdbClient *adbClient, const DeviceSession *deviceSession, QWidget *parent)
    : QWidget(parent), adb(adbClient), session(deviceSession)
{
    refresh_pushbutton = new QPushButton(tr("Refresh"));
    refresh_pushbutton->setObjectName("sysinfoRefreshButton");
    refresh_pushbutton->setToolTip(tr("Read the device's information again"));
    copy_toolbutton = new QToolButton();
    copy_toolbutton->setObjectName("sysinfoCopyButton");
    copy_toolbutton->setIcon(QIcon::fromTheme("edit-copy", style()->standardIcon(QStyle::SP_FileDialogContentsView)));
    copy_toolbutton->setToolTip(tr("Copy all as text"));
    saveText_toolbutton = new QToolButton();
    saveText_toolbutton->setObjectName("sysinfoSaveTextButton");
    saveText_toolbutton->setText(tr("Save text"));
    saveText_toolbutton->setToolTip(tr("Save as text into this run's data folder"));
    saveJson_toolbutton = new QToolButton();
    saveJson_toolbutton->setObjectName("sysinfoSaveJsonButton");
    saveJson_toolbutton->setText(tr("Save JSON"));
    saveJson_toolbutton->setToolTip(tr("Save as JSON into this run's data folder"));
    status_label = new QLabel();
    status_label->setObjectName("sysinfoStatusLabel");

    info_treewidget = new QTreeWidget();
    info_treewidget->setObjectName("sysinfoTree");
    info_treewidget->setColumnCount(2);
    info_treewidget->setHeaderLabels({tr("Name"), tr("Value")});
    info_treewidget->setAlternatingRowColors(true);
    info_treewidget->setSelectionMode(QAbstractItemView::ExtendedSelection);
    info_treewidget->setContextMenuPolicy(Qt::CustomContextMenu);
    info_treewidget->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    info_treewidget->setWordWrap(true);

    auto *toolbar = new QHBoxLayout();
    toolbar->addWidget(refresh_pushbutton);
    toolbar->addWidget(copy_toolbutton);
    toolbar->addWidget(saveText_toolbutton);
    toolbar->addWidget(saveJson_toolbutton);
    toolbar->addWidget(status_label, 1);
    auto *layout = new QVBoxLayout(this);
    layout->addLayout(toolbar);
    layout->addWidget(info_treewidget);

    connect(refresh_pushbutton, &QPushButton::clicked, this, &SystemInfoView::refresh);
    connect(copy_toolbutton, &QToolButton::clicked, this, [this]()
    {
        QApplication::clipboard()->setText(SystemInfo::toText(shown));
        status_label->setText(tr("Copied"));
    });
    connect(saveText_toolbutton, &QToolButton::clicked, this, [this]() { save(false); });
    connect(saveJson_toolbutton, &QToolButton::clicked, this, [this]() { save(true); });
    connect(info_treewidget, &QTreeWidget::customContextMenuRequested, this, [this](const QPoint &pos)
    {
        QTreeWidgetItem *item = info_treewidget->itemAt(pos);
        if (!item || !item->parent())
            {
                return;
            }
        //the menu runs its own event loop: a refresh meanwhile deletes the item, its texts are taken now
        const QString key = item->text(0);
        const QString text = item->text(1);
        QMenu menu;
        QAction *value = menu.addAction(tr("Copy value"));
        QAction *line = menu.addAction(tr("Copy line"));
        QAction *chosen = menu.exec(info_treewidget->viewport()->mapToGlobal(pos));
        if (chosen == value)
            {
                QApplication::clipboard()->setText(text);
            }
        else if (chosen == line)
            {
                QApplication::clipboard()->setText(key + ": " + text);
            }
    });
    for (QWidget *widget : {static_cast<QWidget *>(copy_toolbutton), static_cast<QWidget *>(saveText_toolbutton), static_cast<QWidget *>(saveJson_toolbutton)})
        {
            widget->setEnabled(false);
        }
}

void SystemInfoView::deviceChanged(bool usable)
{
    usableDevice = usable;
    stale = true;
    ++request;
    if (isVisible())
        {
            refresh();
        }
}

void SystemInfoView::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (stale)
        {
            refresh();
        }
}

void SystemInfoView::refresh()
{
    stale = false;
    const int number = ++request;
    if (!usableDevice || session->serial.isEmpty())
        {
            showSections({});
            status_label->setText(tr("No device to read"));
            return;
        }
    refresh_pushbutton->setEnabled(false);
    status_label->setText(tr("Reading %1...").arg(session->serial));
    const QString serial = session->serial;
    adb->executeAsync("-s " + serial + " shell " + SystemInfo::command(), this, [this, number, serial](const QString &output)
    {
        if (number != request)
            {
                return;
            }
        refresh_pushbutton->setEnabled(true);
        const QList<SystemInfo::Section> sections = SystemInfo::parse(output);
        showSections(sections);
        status_label->setText(sections.isEmpty() ? tr("No answer from %1: %2").arg(serial, output.trimmed().left(200))
                                                 : tr("%1, read at %2").arg(serial, QTime::currentTime().toString("hh:mm:ss")));
    }, kTimeoutMs);
}

void SystemInfoView::showSections(const QList<SystemInfo::Section> &sections)
{
    shown = sections;
    info_treewidget->clear();
    for (const SystemInfo::Section &section : sections)
        {
            auto *top = new QTreeWidgetItem(info_treewidget, {translated(section.title)});
            QFont bold = top->font(0);
            bold.setBold(true);
            top->setFont(0, bold);
            top->setFirstColumnSpanned(true);
            for (const SystemInfo::Item &item : section.items)
                {
                    auto *row = new QTreeWidgetItem(top, {translated(item.key), item.value});
                    row->setToolTip(1, item.value);
                }
        }
    info_treewidget->expandAll();
    for (QWidget *widget : {static_cast<QWidget *>(copy_toolbutton), static_cast<QWidget *>(saveText_toolbutton), static_cast<QWidget *>(saveJson_toolbutton)})
        {
            widget->setEnabled(!sections.isEmpty());
        }
}

void SystemInfoView::save(bool json)
{
    const QString folder = AppPaths::sessionDir(sessionFolder);
    QDir().mkpath(folder);
    //not StatsCsv::fileName: that one also drops leading dots and turns an empty name into "_"
    static const QRegularExpression unsafe("[^A-Za-z0-9._-]");
    const QString path = folder + "device_" + QString(session->serial).replace(unsafe, "_") + "_"
                         + QDateTime::currentDateTime().toString("yyyy-MM-dd_hh.mm.ss") + (json ? ".json" : ".txt");
    QString error;
    if (!TextFile::save(path, json ? QJsonDocument(SystemInfo::toJson(shown)).toJson(QJsonDocument::Indented) : SystemInfo::toText(shown).toUtf8(),
                        &error, QIODevice::Text))
        {
            notify::showSavedToast(this, tr("Not saved: %1").arg(error));
            return;
        }
    notify::showSavedToast(this, tr("Saved the device's information → %1").arg(QDir::toNativeSeparators(path)), path);
}
