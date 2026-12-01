/* Author: Yuriy Kuzin
 * Files tab, Browse: the device's folders. Open folders, copy files to the computer and back, rename, delete,
 * make folders. An app's own folder is read as the app (run-as) when it is debuggable, anything as root when asked.
 */
#ifndef FILEBROWSERVIEW_H
#define FILEBROWSERVIEW_H

#include <QCheckBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QStandardItemModel>
#include <QTableView>
#include <QToolButton>
#include <QWidget>
#include "devicesession.h"
#include "filetransfer.h"
#include "remotefiles.h"

class AdbClient;

class FileBrowserView : public QWidget
{
    Q_OBJECT
public:
    FileBrowserView(AdbClient *adbClient, const DeviceSession *deviceSession, QWidget *parent = nullptr);

    QLineEdit *path_lineedit;
    QToolButton *up_toolbutton;
    QToolButton *refresh_toolbutton;
    QToolButton *places_toolbutton;
    QCheckBox *root_checkbox;
    QPushButton *pull_pushbutton;
    QPushButton *push_pushbutton;
    QToolButton *newFolder_toolbutton;
    QToolButton *cancel_toolbutton;
    QLabel *status_label;
    QTableView *files_tableview;
    QStandardItemModel *files_model;
    FileTransfer *transfer;

    QString currentPath() const { return listing.path; }
    //the names chosen in the table
    QStringList selectedNames() const;

signals:
    //watch what happens in this folder (File activity)
    void watchFolder(const QString &folder, bool asRoot);

public slots:
    void open(const QString &path);
    void refresh();
    //the chosen files and folders into this folder of the computer
    void pullTo(const QString &localFolder);
    //files of the computer into the folder shown
    void pushFiles(const QStringList &localPaths);
    void rename(const QString &name, const QString &newName);
    void makeFolder(const QString &name);
    //asks first
    void remove(const QStringList &names);
    //another device: read again when shown
    void deviceChanged(bool usable);

protected:
    void showEvent(QShowEvent *event) override;
    //files dropped from the computer
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void listed(const QString &path, const QString &output);
    void activated(const QModelIndex &index);
    void contextMenu(const QPoint &pos);
    void askPull();
    void askPush();
    void askRename();
    void askNewFolder();
    void runCommand(const QString &command, const QString &done);
    void transferProgress(int done, int count, const QString &name);
    void transferFinished(int copied, const QStringList &errors);
    void updateButtons();
    void setStatus(const QString &text, bool problem = false);
    //the app whose folder this is (read through run-as), or none
    QString package() const;
    FileTransfer::Access access() const;
    //the command as root, or as the app, or as the shell
    QString wrapped(const QString &command) const;
    const RemoteFiles::Entry *entry(const QString &name) const;

    AdbClient *adb;
    const DeviceSession *session;
    QSortFilterProxyModel *sorted;
    RemoteFiles::Listing listing;
    //what a transfer is doing: pulled into a folder (opened by the toast), pushed (read again after)
    QString pullFolder;
    bool pushing = false;
    bool stale = true;
    //an answer for a folder or device left meanwhile is dropped
    int request = 0;
};

#endif // FILEBROWSERVIEW_H
