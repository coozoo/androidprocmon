/* Author: Yuriy Kuzin
 */
#include "adbexecute.h"

#include <QDateTime>
#include <QDir>
#include <QDockWidget>
#include <QFile>
#include <QGroupBox>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QMenu>
#include <QShortcut>
#include <QStyle>
#include <QVBoxLayout>
#include "apppaths.h"
#include "savedtoast.h"
#include "textfile.h"

namespace {
const int kHistorySize = 500;
}

adbExecute::adbExecute(QMainWindow *parent) : QMainWindow(parent)
{
    adb = new AdbClient(this);
    historyDir = AppPaths::configDir();
    QDir().mkpath(historyDir);
    //history from file: oldest first there, newest first here, each command once
    QStringList history;
    const QStringList lines = TextFile::read(historyDir + "/exec_history").split("\n");
    for (auto it = lines.crbegin(); it != lines.crend(); ++it)
        {
            if (!it->isEmpty() && !history.contains(*it))
                {
                    history << *it;
                }
        }
    history = history.mid(0, kHistorySize);
    historyModel = new QStringListModel(history, this);
    completer = new QCompleter(historyModel, this);
    completer->setMaxVisibleItems(10);
    completer->setCompletionMode(QCompleter::PopupCompletion);
    completer->setCaseSensitivity(Qt::CaseInsensitive);
    //the file again with each command once
    QStringList oldestFirst = history;
    std::reverse(oldestFirst.begin(), oldestFirst.end());
    TextFile::rewrite(historyDir + "/exec_history", oldestFirst.join("\n"));

    procexecGetSU_checkbox = new QCheckBox(tr("SU"));
    procexecGetSU_checkbox->setObjectName("consoleSuCheck");
    procexecGetSU_checkbox->setToolTip(tr("Execute as root (su; the device has to be rooted)"));
    executeUseLoop_checkbox = new QCheckBox(tr("Use Loop"));
    executeUseLoop_checkbox->setObjectName("consoleLoopCheck");
    executeUseLoop_checkbox->setToolTip(tr("Run the last command again and again"));
    executeUseLoopDelay_spinbox = new QSpinBox();
    executeUseLoopDelay_spinbox->setMinimum(1);
    executeUseLoopDelay_spinbox->setValue(5);
    executeUseLoopDelay_spinbox->setSuffix(tr(" s"));
    executeUseLoopDelay_spinbox->setToolTip(tr("Pause between the runs"));
    snippets_toolbutton = new QToolButton();
    snippets_toolbutton->setObjectName("consoleSnippetsButton");
    snippets_toolbutton->setText(tr("Snippets"));
    snippets_toolbutton->setToolTip(tr("Quick commands (yours: console_snippets in the config folder, \"name|command\")"));
    snippets_toolbutton->setPopupMode(QToolButton::InstantPopup);
    snippets_toolbutton->setToolButtonStyle(Qt::ToolButtonTextOnly);
    auto *snippetMenu = new QMenu(snippets_toolbutton);
    snippets_toolbutton->setMenu(snippetMenu);
    //filled when opened: the user's file can change meanwhile
    connect(snippetMenu, &QMenu::aboutToShow, this, [this, snippetMenu]()
    {
        snippetMenu->clear();
        for (const auto &snippet : snippets(historyDir))
            {
                QAction *action = snippetMenu->addAction(snippet.first);
                action->setToolTip(snippet.second);
                const QString command = snippet.second;
                connect(action, &QAction::triggered, this, [this, command]() { currentTab()->insertCommand(command); });
            }
    });
    newTab_toolbutton = new QToolButton();
    newTab_toolbutton->setObjectName("consoleNewTabButton");
    newTab_toolbutton->setText("+");
    newTab_toolbutton->setToolTip(tr("Another console (a shell of its own)"));
    find_lineedit = new QLineEdit();
    find_lineedit->setObjectName("consoleFindEdit");
    find_lineedit->setPlaceholderText(tr("Find in output"));
    find_lineedit->setToolTip(tr("Enter: next, Shift+Enter: previous (Ctrl+F)"));
    find_lineedit->setClearButtonEnabled(true);
    find_lineedit->setMaximumWidth(180);
    save_toolbutton = new QToolButton();
    save_toolbutton->setObjectName("consoleSaveButton");
    save_toolbutton->setIcon(QIcon(QPixmap(":/images/disc-floopy.png")));
    save_toolbutton->setToolTip(tr("Save the output to a file in the data folder"));
    clear_toolbutton = new QToolButton();
    clear_toolbutton->setObjectName("consoleClearButton");
    clear_toolbutton->setIcon(QIcon(QPixmap(":/images/cleaning.png")));
    clear_toolbutton->setToolTip(tr("Clear the output (Ctrl+L)"));

    auto *toolbar = new QHBoxLayout();
    toolbar->addWidget(procexecGetSU_checkbox);
    toolbar->addWidget(executeUseLoop_checkbox);
    toolbar->addWidget(executeUseLoopDelay_spinbox);
    toolbar->addWidget(snippets_toolbutton);
    toolbar->addStretch(1);
    toolbar->addWidget(find_lineedit);
    toolbar->addWidget(save_toolbutton);
    toolbar->addWidget(clear_toolbutton);
    toolbar->addWidget(newTab_toolbutton);

    tabs = new QTabWidget();
    tabs->setObjectName("consoleTabs");
    tabs->setTabsClosable(true);
    tabs->setDocumentMode(true);

    auto *group = new QGroupBox();
    auto *layout = new QVBoxLayout(group);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->addLayout(toolbar);
    layout->addWidget(tabs, 1);

    QDockWidget *execute_dockwidget = new QDockWidget("ADB shell", parent);
    parent->addDockWidget(Qt::RightDockWidgetArea, execute_dockwidget);
    execute_dockwidget->setFeatures(QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetFloatable);
    execute_dockwidget->setAllowedAreas(Qt::AllDockWidgetAreas);
    execute_dockwidget->setWidget(group);

    addTab();

    connect(newTab_toolbutton, &QToolButton::clicked, this, [this]()
    {
        tabs->setCurrentWidget(addTab());
    });
    connect(tabs, &QTabWidget::tabCloseRequested, this, [this](int index)
    {
        //one stays
        if (tabs->count() > 1)
            {
                QWidget *tab = tabs->widget(index);
                tabs->removeTab(index);
                tab->deleteLater();
                tabs->setTabsClosable(tabs->count() > 1);
            }
    });
    connect(tabs, &QTabWidget::currentChanged, this, [this]()
    {
        if (ConsoleTab *tab = currentTab())
            {
                const QSignalBlocker blocker(procexecGetSU_checkbox);
                procexecGetSU_checkbox->setChecked(tab->session->isRoot());
            }
    });
    connect(procexecGetSU_checkbox, &QCheckBox::toggled, this, [this](bool root) { currentTab()->setRoot(root); });
    const auto updateLoop = [this]()
    {
        currentTab()->setLoop(executeUseLoop_checkbox->isChecked() ? executeUseLoopDelay_spinbox->value() : 0);
    };
    connect(executeUseLoop_checkbox, &QCheckBox::toggled, this, updateLoop);
    connect(executeUseLoopDelay_spinbox, &QSpinBox::valueChanged, this, updateLoop);
    connect(find_lineedit, &QLineEdit::returnPressed, this, [this]()
    {
        const bool found = currentTab()->find(find_lineedit->text(), QGuiApplication::keyboardModifiers() & Qt::ShiftModifier);
        find_lineedit->setStyleSheet(found ? QString() : QString("QLineEdit { background: #ffd0d0; }"));
    });
    auto *findShortcut = new QShortcut(QKeySequence::Find, group, nullptr, nullptr, Qt::WidgetWithChildrenShortcut);
    connect(findShortcut, &QShortcut::activated, this, [this]()
    {
        find_lineedit->setFocus();
        find_lineedit->selectAll();
    });
    connect(save_toolbutton, &QToolButton::clicked, this, &adbExecute::saveOutput);
    connect(clear_toolbutton, &QToolButton::clicked, this, [this]() { currentTab()->clearOutput(); });
}

adbExecute::~adbExecute()
{
    //the tabs before the AdbClient they hold (children go in the order they came, adb first)
    delete tabs;
}

ConsoleTab *adbExecute::currentTab() const
{
    return qobject_cast<ConsoleTab *>(tabs->currentWidget());
}

ConsoleTab *adbExecute::addTab()
{
    auto *tab = new ConsoleTab(adb, completer);
    tab->setSerial(androidDevice);
    const int number = tabs->count() + 1;
    tabs->addTab(tab, tr("Shell %1").arg(number));
    //the last tab stays: no close button on it alone
    tabs->setTabsClosable(tabs->count() > 1);
    connect(tab, &ConsoleTab::commandRun, this, &adbExecute::remember);
    connect(tab, &ConsoleTab::rootFailed, this, [this, tab]()
    {
        if (tab == currentTab())
            {
                const QSignalBlocker blocker(procexecGetSU_checkbox);
                procexecGetSU_checkbox->setChecked(false);
            }
    });
    return tab;
}

/* the command on top of the history (once), and at the end of exec_history */
void adbExecute::remember(const QString &command)
{
    if (command.isEmpty())
        {
            return;
        }
    QStringList history = historyModel->stringList();
    history.removeAll(command);
    history.prepend(command);
    historyModel->setStringList(history.mid(0, kHistorySize));
    TextFile::appendLine(historyDir + "/exec_history", command);
}

void adbExecute::setadbBinary(const QString &binary)
{
    adb->setBinary(binary);
}

void adbExecute::on_androidDeviceChanged(QString strAndroidDevice)
{
    androidDevice = strAndroidDevice;
    for (int i = 0; i < tabs->count(); ++i)
        {
            if (auto *tab = qobject_cast<ConsoleTab *>(tabs->widget(i)))
                {
                    tab->setSerial(strAndroidDevice);
                }
        }
}

QList<QPair<QString, QString>> adbExecute::snippets(const QString &configDir)
{
    QList<QPair<QString, QString>> list{
        {tr("Packages"), "pm list packages"},
        {tr("Third-party packages"), "pm list packages -3"},
        {tr("Path of a package"), "pm path "},
        {tr("Force-stop an app"), "am force-stop "},
        {tr("Start an app"), "monkey -c android.intent.category.LAUNCHER 1 -p "},
        {tr("Clear an app's data"), "pm clear "},
        {tr("Key: Home"), "input keyevent 3"},
        {tr("Key: Back"), "input keyevent 4"},
        {tr("Type text"), "input text "},
        {tr("Screenshot to /sdcard"), "screencap -p /sdcard/screen.png"},
        {tr("Screen size and density"), "wm size; wm density"},
        {tr("Battery"), "dumpsys battery"},
        {tr("Properties"), "getprop"},
        {tr("Free storage"), "df -h"},
        {tr("Memory"), "cat /proc/meminfo"},
        {tr("Running activities"), "dumpsys activity activities | grep -i -E 'mResumedActivity|topResumedActivity'"},
    };
    const QStringList own = TextFile::read(configDir + "/console_snippets").split('\n');
    for (const QString &line : own)
        {
            const int bar = int(line.indexOf('|'));
            if (bar > 0 && !line.trimmed().startsWith('#'))
                {
                    list.append({line.left(bar).trimmed(), line.mid(bar + 1).trimmed()});
                }
        }
    return list;
}

void adbExecute::saveOutput()
{
    const QString folder = AppPaths::sessionDir(sessionFolder);
    QDir().mkpath(folder);
    const QString path = folder + "console_" + QDateTime::currentDateTime().toString("yyyy-MM-dd_hh.mm.ss") + ".txt";
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        {
            notify::showSavedToast(this, tr("Not saved: %1").arg(file.errorString()));
            return;
        }
    file.write(currentTab()->output_plaintextedit->toPlainText().toUtf8());
    file.close();
    notify::showSavedToast(this, tr("Saved the output → %1").arg(QDir::toNativeSeparators(path)), path);
}
