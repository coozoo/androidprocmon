/* Author: Yuriy Kuzin
 */
#include "filebrowserview.h"

#include <QApplication>
#include <QClipboard>
#include <QDateTime>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QMenu>
#include <QMessageBox>
#include <QMimeData>
#include <QSettings>
#include <QShortcut>
#include <QStyle>
#include <QVBoxLayout>
#include "adbclient.h"
#include "filesystem.h"
#include "processactions.h"
#include "savedtoast.h"

namespace {
const int kSortRole = Qt::UserRole + 1;
const int kNameRole = Qt::UserRole + 2;
const int kDirRole = Qt::UserRole + 3;
const char kPullFolderSetting[] = "fileBrowser/pullFolder";
const char kPushFolderSetting[] = "fileBrowser/pushFolder";
const char kHome[] = "/sdcard";

//folders first, whichever way the column is sorted
class DirsFirst : public QSortFilterProxyModel
{
public:
    using QSortFilterProxyModel::QSortFilterProxyModel;

protected:
    bool lessThan(const QModelIndex &left, const QModelIndex &right) const override
    {
        const bool leftDir = left.siblingAtColumn(0).data(kDirRole).toBool();
        const bool rightDir = right.siblingAtColumn(0).data(kDirRole).toBool();
        if (leftDir != rightDir)
            {
                return sortOrder() == Qt::AscendingOrder ? leftDir : rightDir;
            }
        return QSortFilterProxyModel::lessThan(left, right);
    }
};

QStandardItem *item(const QString &text, const QVariant &sortKey)
{
    auto *item = new QStandardItem(text);
    item->setData(sortKey, kSortRole);
    return item;
}
}

FileBrowserView::FileBrowserView(AdbClient *adbClient, const DeviceSession *deviceSession, QWidget *parent)
    : QWidget(parent), adb(adbClient), session(deviceSession)
{
    transfer = new FileTransfer(this);
    QStyle *st = style();

    up_toolbutton = new QToolButton();
    up_toolbutton->setObjectName("browserUpButton");
    up_toolbutton->setIcon(st->standardIcon(QStyle::SP_FileDialogToParent));
    up_toolbutton->setToolTip(tr("The folder above (Backspace)"));
    refresh_toolbutton = new QToolButton();
    refresh_toolbutton->setObjectName("browserRefreshButton");
    refresh_toolbutton->setIcon(st->standardIcon(QStyle::SP_BrowserReload));
    refresh_toolbutton->setToolTip(tr("Read the folder again (F5)"));
    places_toolbutton = new QToolButton();
    places_toolbutton->setObjectName("browserPlacesButton");
    places_toolbutton->setIcon(st->standardIcon(QStyle::SP_DirHomeIcon));
    places_toolbutton->setToolTip(tr("Shared storage; the arrow: other places"));
    places_toolbutton->setPopupMode(QToolButton::MenuButtonPopup);
    auto *places = new QMenu(places_toolbutton);
    const QList<QPair<QString, QString>> placeList = {
        {tr("Shared storage"), "/sdcard"},
        {tr("Downloads"), "/sdcard/Download"},
        {tr("Camera"), "/sdcard/DCIM"},
        {tr("Temporary (adb's own)"), "/data/local/tmp"},
        {tr("Root of the device"), "/"},
    };
    for (const auto &place : placeList)
        {
            const QString path = place.second;
            places->addAction(place.first + "   " + path, this, [this, path]() { open(path); });
        }
    places_toolbutton->setMenu(places);
    path_lineedit = new QLineEdit();
    path_lineedit->setObjectName("browserPathEdit");
    path_lineedit->setToolTip(tr("The folder on the device; type one and press Enter"));
    root_checkbox = new QCheckBox(tr("Root"));
    root_checkbox->setObjectName("browserRootCheck");
    root_checkbox->setToolTip(tr("Read and change everything as root (su; a rooted device).\n"
                                 "Without it an app's own folder (/data/data/<package>) is read as the app when it is debuggable."));
    pull_pushbutton = new QPushButton(st->standardIcon(QStyle::SP_ArrowDown), tr("Pull..."));
    pull_pushbutton->setObjectName("browserPullButton");
    pull_pushbutton->setToolTip(tr("Copy the chosen files and folders to the computer"));
    push_pushbutton = new QPushButton(st->standardIcon(QStyle::SP_ArrowUp), tr("Push..."));
    push_pushbutton->setObjectName("browserPushButton");
    push_pushbutton->setToolTip(tr("Copy files of the computer into this folder (or drop them on the list)"));
    newFolder_toolbutton = new QToolButton();
    newFolder_toolbutton->setObjectName("browserNewFolderButton");
    newFolder_toolbutton->setIcon(st->standardIcon(QStyle::SP_FileDialogNewFolder));
    newFolder_toolbutton->setToolTip(tr("New folder here"));
    cancel_toolbutton = new QToolButton();
    cancel_toolbutton->setObjectName("browserCancelButton");
    cancel_toolbutton->setIcon(st->standardIcon(QStyle::SP_DialogCancelButton));
    cancel_toolbutton->setToolTip(tr("Stop copying (what is copied stays)"));
    cancel_toolbutton->hide();
    status_label = new QLabel();
    status_label->setObjectName("browserStatusLabel");
    status_label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    status_label->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);

    files_model = new QStandardItemModel(this);
    files_model->setHorizontalHeaderLabels({tr("Name"), tr("Size"), tr("Modified"), tr("Permissions"), tr("Owner")});
    sorted = new DirsFirst(this);
    sorted->setSourceModel(files_model);
    sorted->setSortRole(kSortRole);
    sorted->setSortCaseSensitivity(Qt::CaseInsensitive);
    files_tableview = new QTableView();
    files_tableview->setObjectName("browserTable");
    files_tableview->setModel(sorted);
    files_tableview->verticalHeader()->setVisible(false);
    files_tableview->verticalHeader()->setDefaultSectionSize(20);
    files_tableview->setSelectionBehavior(QAbstractItemView::SelectRows);
    files_tableview->setSelectionMode(QAbstractItemView::ExtendedSelection);
    files_tableview->setEditTriggers(QAbstractItemView::NoEditTriggers);
    files_tableview->setSortingEnabled(true);
    files_tableview->sortByColumn(0, Qt::AscendingOrder);
    files_tableview->setShowGrid(false);
    files_tableview->setWordWrap(false);
    files_tableview->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    files_tableview->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    files_tableview->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    files_tableview->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    files_tableview->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    files_tableview->setContextMenuPolicy(Qt::CustomContextMenu);
    files_tableview->setAcceptDrops(true);
    files_tableview->viewport()->setAcceptDrops(true);
    files_tableview->viewport()->installEventFilter(this);

    auto *toolbar = new QHBoxLayout();
    toolbar->addWidget(up_toolbutton);
    toolbar->addWidget(refresh_toolbutton);
    toolbar->addWidget(places_toolbutton);
    toolbar->addWidget(path_lineedit, 1);
    toolbar->addWidget(root_checkbox);
    toolbar->addWidget(newFolder_toolbutton);
    toolbar->addWidget(pull_pushbutton);
    toolbar->addWidget(push_pushbutton);
    auto *statusRow = new QHBoxLayout();
    statusRow->addWidget(status_label, 1);
    statusRow->addWidget(cancel_toolbutton);
    auto *layout = new QVBoxLayout(this);
    layout->addLayout(toolbar);
    layout->addWidget(files_tableview, 1);
    layout->addLayout(statusRow);

    connect(up_toolbutton, &QToolButton::clicked, this, [this]() { open(RemoteFiles::parent(listing.path)); });
    connect(refresh_toolbutton, &QToolButton::clicked, this, &FileBrowserView::refresh);
    connect(places_toolbutton, &QToolButton::clicked, this, [this]() { open(kHome); });
    connect(path_lineedit, &QLineEdit::returnPressed, this, [this]() { open(path_lineedit->text().trimmed()); });
    connect(root_checkbox, &QCheckBox::toggled, this, &FileBrowserView::refresh);
    connect(pull_pushbutton, &QPushButton::clicked, this, &FileBrowserView::askPull);
    connect(push_pushbutton, &QPushButton::clicked, this, &FileBrowserView::askPush);
    connect(newFolder_toolbutton, &QToolButton::clicked, this, &FileBrowserView::askNewFolder);
    connect(cancel_toolbutton, &QToolButton::clicked, transfer, &FileTransfer::cancel);
    connect(files_tableview, &QTableView::activated, this, &FileBrowserView::activated);
    connect(files_tableview, &QTableView::customContextMenuRequested, this, &FileBrowserView::contextMenu);
    connect(files_tableview->selectionModel(), &QItemSelectionModel::selectionChanged, this, &FileBrowserView::updateButtons);
    connect(transfer, &FileTransfer::progress, this, &FileBrowserView::transferProgress);
    connect(transfer, &FileTransfer::finished, this, &FileBrowserView::transferFinished);

    const auto shortcut = [this](const QKeySequence &keys, auto slot)
    {
        auto *s = new QShortcut(keys, files_tableview);
        s->setContext(Qt::WidgetShortcut);
        connect(s, &QShortcut::activated, this, slot);
    };
    shortcut(QKeySequence(Qt::Key_Backspace), [this]() { open(RemoteFiles::parent(listing.path)); });
    shortcut(QKeySequence(Qt::Key_F5), [this]() { refresh(); });
    shortcut(QKeySequence(Qt::Key_F2), [this]() { askRename(); });
    shortcut(QKeySequence::Delete, [this]() { remove(selectedNames()); });

    listing.path = kHome;
    path_lineedit->setText(listing.path);
    updateButtons();
}

QString FileBrowserView::package() const
{
    return root_checkbox->isChecked() ? QString() : ProcessActions::packageOfFolder(listing.path);
}

FileTransfer::Access FileBrowserView::access() const
{
    if (root_checkbox->isChecked())
        {
            return FileTransfer::Access::Root;
        }
    return listing.asApp ? FileTransfer::Access::App : FileTransfer::Access::Shell;
}

QString FileBrowserView::wrapped(const QString &command) const
{
    if (root_checkbox->isChecked())
        {
            return ProcessActions::asRoot(command);
        }
    const QString app = package();
    return app.isEmpty() ? command : ProcessActions::asAppOrShell(app, command);
}

const RemoteFiles::Entry *FileBrowserView::entry(const QString &name) const
{
    for (const RemoteFiles::Entry &e : listing.entries)
        {
            if (e.name == name)
                {
                    return &e;
                }
        }
    return nullptr;
}

QStringList FileBrowserView::selectedNames() const
{
    QStringList names;
    for (const QModelIndex &index : files_tableview->selectionModel()->selectedRows(0))
        {
            names << index.data(kNameRole).toString();
        }
    return names;
}

void FileBrowserView::setStatus(const QString &text, bool problem)
{
    status_label->setStyleSheet(problem ? "QLabel { color: #a04000; }" : QString());
    status_label->setText(text);
    status_label->setToolTip(text);
}

void FileBrowserView::updateButtons()
{
    const bool device = !session->serial.isEmpty();
    const bool busy = transfer->isRunning();
    const bool chosen = !selectedNames().isEmpty();
    pull_pushbutton->setEnabled(device && !busy && chosen);
    //adb push writes as the shell: not into an app's or root's folder
    const bool shellWrites = access() == FileTransfer::Access::Shell;
    push_pushbutton->setEnabled(device && !busy && shellWrites && listing.error.isEmpty());
    push_pushbutton->setToolTip(shellWrites ? tr("Copy files of the computer into this folder (or drop them on the list)")
                                            : tr("adb push writes as the shell: push into /sdcard or /data/local/tmp, "
                                                 "then move it in the console"));
    newFolder_toolbutton->setEnabled(device && listing.error.isEmpty());
    cancel_toolbutton->setVisible(busy);
}

void FileBrowserView::open(const QString &path)
{
    listing.path = RemoteFiles::normalize(path);
    listing.asApp = false;
    path_lineedit->setText(listing.path);
    refresh();
}

void FileBrowserView::refresh()
{
    stale = false;
    const QString path = listing.path;
    if (session->serial.isEmpty())
        {
            files_model->removeRows(0, files_model->rowCount());
            setStatus(tr("No device"));
            return;
        }
    const int asked = ++request;
    setStatus(tr("Reading %1...").arg(path));
    refresh_toolbutton->setEnabled(false);
    adb->executeAsync("-s " + session->serial + " shell " + wrapped(RemoteFiles::listCommand(path)), this,
                      [this, asked, path](const QString &output)
    {
        if (asked != request)
            {
                return;
            }
        refresh_toolbutton->setEnabled(true);
        listed(path, output);
    });
}

void FileBrowserView::listed(const QString &path, const QString &output)
{
    const RemoteFiles::Listing read = RemoteFiles::parseListing(path, output);
    listing = read;
    files_model->removeRows(0, files_model->rowCount());
    const QString app = package();
    if (!read.error.isEmpty())
        {
            QString why = read.error;
            if (!app.isEmpty() && why.contains("denied", Qt::CaseInsensitive))
                {
                    why += tr(" (the app is not debuggable: root is needed)");
                }
            setStatus(tr("Can't open %1: %2").arg(path, why), true);
            updateButtons();
            return;
        }
    QStyle *st = style();
    for (const RemoteFiles::Entry &e : read.entries)
        {
            QStandardItem *name = item(e.name, e.name.toLower());
            name->setData(e.name, kNameRole);
            name->setData(e.dir, kDirRole);
            QStyle::StandardPixmap icon = e.dir ? (e.link ? QStyle::SP_DirLinkIcon : QStyle::SP_DirIcon)
                                                : (e.link ? QStyle::SP_FileLinkIcon : QStyle::SP_FileIcon);
            name->setIcon(st->standardIcon(icon));
            if (e.link)
                {
                    name->setToolTip(e.name + " → " + e.target);
                }
            //a folder's size is the size of its list of names: not shown
            QStandardItem *size = e.dir ? item(QString(), -1) : item(FileSystem::formatBytes(double(e.size)), e.size);
            size->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            const QString when = e.modified > 0 ? QDateTime::fromSecsSinceEpoch(e.modified).toString("yyyy-MM-dd hh:mm") : QString();
            QStandardItem *modified = item(when, e.modified);
            QStandardItem *mode = item(e.mode, e.mode);
            QStandardItem *owner = item(e.owner + ":" + e.group, e.owner + ":" + e.group);
            files_model->appendRow({name, size, modified, mode, owner});
        }
    QString status = tr("%n item(s)", nullptr, int(read.entries.size()));
    if (read.asApp)
        {
            status += tr(", read as %1 (run-as)").arg(app);
        }
    else if (root_checkbox->isChecked())
        {
            status += tr(", read as root");
        }
    if (read.unreadable)
        {
            status = tr("Its names can't be read (Permission denied)") + (root_checkbox->isChecked() ? QString() : tr("; root can"));
        }
    setStatus(status, read.unreadable);
    updateButtons();
}

void FileBrowserView::activated(const QModelIndex &index)
{
    const QString name = index.siblingAtColumn(0).data(kNameRole).toString();
    if (index.siblingAtColumn(0).data(kDirRole).toBool())
        {
            open(RemoteFiles::join(listing.path, name));
        }
    else
        {
            askPull();
        }
}

void FileBrowserView::contextMenu(const QPoint &pos)
{
    const QStringList names = selectedNames();
    QMenu menu(this);
    QAction *openAction = nullptr;
    QAction *pull = nullptr;
    QAction *renameAction = nullptr;
    QAction *removeAction = nullptr;
    QAction *copy = nullptr;
    QString folder = listing.path;
    if (names.size() == 1)
        {
            const RemoteFiles::Entry *chosen = entry(names.first());
            if (chosen && chosen->dir)
                {
                    openAction = menu.addAction(tr("Open"));
                    folder = RemoteFiles::join(listing.path, chosen->name);
                }
        }
    if (!names.isEmpty())
        {
            pull = menu.addAction(style()->standardIcon(QStyle::SP_ArrowDown), tr("Pull..."));
            pull->setEnabled(pull_pushbutton->isEnabled());
            if (names.size() == 1)
                {
                    renameAction = menu.addAction(tr("Rename..."));
                }
            removeAction = menu.addAction(style()->standardIcon(QStyle::SP_TrashIcon), tr("Delete..."));
            copy = menu.addAction(tr("Copy path"));
            menu.addSeparator();
        }
    QAction *newFolder = menu.addAction(style()->standardIcon(QStyle::SP_FileDialogNewFolder), tr("New folder..."));
    newFolder->setEnabled(newFolder_toolbutton->isEnabled());
    QAction *watch = menu.addAction(tr("Watch file activity in %1").arg(QFileInfo(folder).fileName().isEmpty() ? folder : QFileInfo(folder).fileName()));
    //the menu waits: a refresh meanwhile changes the listing, what was chosen is kept
    const bool asRoot = root_checkbox->isChecked();
    QAction *chosen = menu.exec(files_tableview->viewport()->mapToGlobal(pos));
    if (!chosen)
        {
            return;
        }
    if (chosen == openAction)
        {
            open(folder);
        }
    else if (chosen == pull)
        {
            askPull();
        }
    else if (chosen == renameAction)
        {
            askRename();
        }
    else if (chosen == removeAction)
        {
            remove(names);
        }
    else if (chosen == copy)
        {
            QStringList paths;
            for (const QString &name : names)
                {
                    paths << RemoteFiles::join(listing.path, name);
                }
            QApplication::clipboard()->setText(paths.join('\n'));
        }
    else if (chosen == newFolder)
        {
            askNewFolder();
        }
    else if (chosen == watch)
        {
            emit watchFolder(folder, asRoot);
        }
}

void FileBrowserView::askPull()
{
    if (!pull_pushbutton->isEnabled())
        {
            return;
        }
    QSettings settings;
    const QString folder = QFileDialog::getExistingDirectory(this, tr("Pull into"), settings.value(kPullFolderSetting, QDir::homePath()).toString());
    if (folder.isEmpty())
        {
            return;
        }
    settings.setValue(kPullFolderSetting, folder);
    pullTo(folder);
}

void FileBrowserView::pullTo(const QString &localFolder)
{
    const QStringList names = selectedNames();
    if (names.isEmpty() || transfer->isRunning() || session->serial.isEmpty())
        {
            return;
        }
    const FileTransfer::Access how = access();
    QList<FileTransfer::Item> items;
    QStringList skipped, existing;
    for (const QString &name : names)
        {
            const RemoteFiles::Entry *e = entry(name);
            if (!e)
                {
                    continue;
                }
            //through run-as or su a file's bytes come, not a folder's
            if (e->dir && how != FileTransfer::Access::Shell)
                {
                    skipped << name;
                    continue;
                }
            FileTransfer::Item copy;
            copy.remote = RemoteFiles::join(listing.path, name);
            copy.local = QDir(localFolder).filePath(FileTransfer::localName(name));
            copy.size = e->dir || e->link ? -1 : e->size;
            if (QFileInfo::exists(copy.local))
                {
                    existing << name;
                }
            items << copy;
        }
    if (!existing.isEmpty()
        && QMessageBox::question(this, tr("Pull"), tr("%1 already has %2.\nReplace?").arg(localFolder, existing.mid(0, 10).join(", ")))
               != QMessageBox::Yes)
        {
            return;
        }
    if (items.isEmpty())
        {
            setStatus(tr("Folders can be pulled only where the shell can read them (not through run-as or root)"), true);
            return;
        }
    pullFolder = localFolder;
    pushing = false;
    transfer->pull(adb->binary(), session->serial, items, how, package());
    if (!skipped.isEmpty())
        {
            setStatus(tr("Folders left out (only files through run-as or root): %1").arg(skipped.join(", ")), true);
        }
    updateButtons();
}

void FileBrowserView::askPush()
{
    if (!push_pushbutton->isEnabled())
        {
            return;
        }
    QSettings settings;
    const QStringList files = QFileDialog::getOpenFileNames(this, tr("Push into %1").arg(listing.path),
                                                            settings.value(kPushFolderSetting, QDir::homePath()).toString());
    if (files.isEmpty())
        {
            return;
        }
    settings.setValue(kPushFolderSetting, QFileInfo(files.first()).absolutePath());
    pushFiles(files);
}

void FileBrowserView::pushFiles(const QStringList &localPaths)
{
    if (localPaths.isEmpty() || transfer->isRunning() || session->serial.isEmpty())
        {
            return;
        }
    if (access() != FileTransfer::Access::Shell)
        {
            setStatus(tr("adb push writes as the shell: push into /sdcard or /data/local/tmp, then move it in the console"), true);
            return;
        }
    QStringList existing;
    for (const QString &local : localPaths)
        {
            if (entry(QFileInfo(local).fileName()))
                {
                    existing << QFileInfo(local).fileName();
                }
        }
    if (!existing.isEmpty()
        && QMessageBox::question(this, tr("Push"), tr("%1 already has %2.\nReplace?").arg(listing.path, existing.mid(0, 10).join(", ")))
               != QMessageBox::Yes)
        {
            return;
        }
    pushing = true;
    pullFolder.clear();
    transfer->push(adb->binary(), session->serial, localPaths, listing.path);
    updateButtons();
}

void FileBrowserView::transferProgress(int done, int count, const QString &name)
{
    setStatus((pushing ? tr("Pushing %1 of %2: %3") : tr("Pulling %1 of %2: %3")).arg(done + 1).arg(count).arg(name));
    updateButtons();
}

void FileBrowserView::transferFinished(int copied, const QStringList &errors)
{
    QString text = pushing ? tr("Pushed %n file(s)", nullptr, copied) : tr("Pulled %n item(s)", nullptr, copied);
    if (!errors.isEmpty())
        {
            text += "; " + tr("not copied: %1").arg(errors.join("; "));
        }
    setStatus(text, !errors.isEmpty());
    if (!pushing && copied > 0)
        {
            notify::showSavedToast(this, tr("Pulled into %1").arg(pullFolder), pullFolder);
        }
    updateButtons();
    if (pushing)
        {
            //the status stays: the folder is read again, its count is not needed
            const QString said = status_label->text();
            const bool problem = !errors.isEmpty();
            stale = false;
            const int asked = ++request;
            const QString path = listing.path;
            adb->executeAsync("-s " + session->serial + " shell " + wrapped(RemoteFiles::listCommand(path)), this,
                              [this, asked, path, said, problem](const QString &output)
            {
                if (asked == request)
                    {
                        listed(path, output);
                        setStatus(said, problem);
                    }
            });
        }
}

void FileBrowserView::runCommand(const QString &command, const QString &done)
{
    if (command.isEmpty() || session->serial.isEmpty())
        {
            return;
        }
    const QString path = listing.path;
    adb->executeAsync("-s " + session->serial + " shell " + wrapped(command), this, [this, done, path](const QString &output)
    {
        const QString error = RemoteFiles::commandError(output);
        //read again, then tell what happened (the listing's count would hide it)
        const int asked = ++request;
        adb->executeAsync("-s " + session->serial + " shell " + wrapped(RemoteFiles::listCommand(path)), this,
                          [this, asked, path, done, error](const QString &listingOutput)
        {
            if (asked != request)
                {
                    return;
                }
            listed(path, listingOutput);
            if (error.isEmpty())
                {
                    setStatus(done);
                }
            else
                {
                    setStatus(tr("Failed: %1").arg(error), true);
                }
        });
    });
}

void FileBrowserView::askRename()
{
    const QStringList names = selectedNames();
    if (names.size() != 1)
        {
            return;
        }
    bool ok = false;
    const QString newName = QInputDialog::getText(this, tr("Rename"), tr("New name:"), QLineEdit::Normal, names.first(), &ok).trimmed();
    if (ok && newName != names.first())
        {
            rename(names.first(), newName);
        }
}

void FileBrowserView::rename(const QString &name, const QString &newName)
{
    if (!RemoteFiles::isValidName(newName))
        {
            setStatus(tr("Not a name: %1").arg(newName), true);
            return;
        }
    if (entry(newName))
        {
            setStatus(tr("%1 is already there").arg(newName), true);
            return;
        }
    runCommand(RemoteFiles::renameCommand(RemoteFiles::join(listing.path, name), RemoteFiles::join(listing.path, newName)),
               tr("Renamed %1 to %2").arg(name, newName));
}

void FileBrowserView::askNewFolder()
{
    bool ok = false;
    const QString name = QInputDialog::getText(this, tr("New folder"), tr("Name:"), QLineEdit::Normal, QString(), &ok).trimmed();
    if (ok)
        {
            makeFolder(name);
        }
}

void FileBrowserView::makeFolder(const QString &name)
{
    if (!RemoteFiles::isValidName(name))
        {
            setStatus(tr("Not a name: %1").arg(name), true);
            return;
        }
    runCommand(RemoteFiles::makeFolderCommand(RemoteFiles::join(listing.path, name)), tr("Made %1").arg(name));
}

void FileBrowserView::remove(const QStringList &names)
{
    if (names.isEmpty())
        {
            return;
        }
    QStringList paths;
    for (const QString &name : names)
        {
            paths << RemoteFiles::join(listing.path, name);
        }
    QString shown = names.mid(0, 10).join("\n");
    if (names.size() > 10)
        {
            shown += "\n" + tr("and %n more", nullptr, int(names.size() - 10));
        }
    const QString question = tr("Delete from %1 on the device, folders with all in them?\n\n%2\n\nThis can't be undone.")
                                 .arg(listing.path, shown);
    if (QMessageBox::warning(this, tr("Delete"), question, QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
        {
            return;
        }
    runCommand(RemoteFiles::removeCommand(paths), tr("Deleted %n item(s)", nullptr, int(names.size())));
}

void FileBrowserView::deviceChanged(bool usable)
{
    ++request;
    stale = true;
    files_model->removeRows(0, files_model->rowCount());
    listing.entries.clear();
    listing.error.clear();
    setStatus(QString());
    if (isVisible() && usable)
        {
            refresh();
        }
    updateButtons();
}

void FileBrowserView::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (stale)
        {
            refresh();
        }
}

bool FileBrowserView::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == files_tableview->viewport())
        {
            if (event->type() == QEvent::DragEnter || event->type() == QEvent::DragMove)
                {
                    auto *drag = static_cast<QDropEvent *>(event);
                    if (drag->mimeData()->hasUrls() && push_pushbutton->isEnabled())
                        {
                            drag->acceptProposedAction();
                            return true;
                        }
                }
            else if (event->type() == QEvent::Drop)
                {
                    auto *drop = static_cast<QDropEvent *>(event);
                    QStringList files;
                    for (const QUrl &url : drop->mimeData()->urls())
                        {
                            if (url.isLocalFile())
                                {
                                    files << url.toLocalFile();
                                }
                        }
                    drop->acceptProposedAction();
                    pushFiles(files);
                    return true;
                }
        }
    return QWidget::eventFilter(watched, event);
}
