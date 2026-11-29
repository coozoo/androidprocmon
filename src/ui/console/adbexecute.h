/* Author: Yuriy Kuzin
 * Execute section: console tabs (a shell on the device each), with history, snippets, su, loop.
 */
#ifndef ADBEXECUTE_H
#define ADBEXECUTE_H

#include <QCheckBox>
#include <QCompleter>
#include <QLineEdit>
#include <QMainWindow>
#include <QSpinBox>
#include <QStringListModel>
#include <QTabWidget>
#include <QToolButton>
#include "adbclient.h"
#include "consoletab.h"

class adbExecute : public QMainWindow
{
    Q_OBJECT
public:
    explicit adbExecute(QMainWindow *parent = nullptr);
    ~adbExecute();

    QCheckBox *procexecGetSU_checkbox;
    QCheckBox *executeUseLoop_checkbox;
    QSpinBox *executeUseLoopDelay_spinbox;
    QToolButton *snippets_toolbutton;
    QToolButton *newTab_toolbutton;
    QLineEdit *find_lineedit;
    QToolButton *save_toolbutton;
    QToolButton *clear_toolbutton;
    QTabWidget *tabs;
    //the commands run, newest first (shared by the tabs, kept in exec_history)
    QStringListModel *historyModel;
    QCompleter *completer;

    ConsoleTab *currentTab() const;
    ConsoleTab *addTab();

    void setadbBinary(const QString &binary);
    QString getadbBinary() const { return adb->binary(); }
    QString getandroidDevice() const { return androidDevice; }
    //the folder of this run (where "Save" puts the output)
    void setSessionFolder(const QString &folder) { sessionFolder = folder; }
    //the quick commands: built in, and the user's own (console_snippets in the config folder: "name|command")
    static QList<QPair<QString, QString>> snippets(const QString &configDir);

public slots:
    void on_androidDeviceChanged(QString strAndroidDevice);

private:
    void remember(const QString &command);
    void saveOutput();

    AdbClient *adb;
    QString androidDevice;
    QString historyDir;
    QString sessionFolder;
};

#endif // ADBEXECUTE_H
