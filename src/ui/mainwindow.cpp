/* Author: Yuriy Kuzin
 * genarated by qt just a few strings are mine
 */
#include "mainwindow.h"
#include "apmlog.h"
#include "ui_mainwindow.h"

#include <QDateTime>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QLabel>
#include <QMenu>
#include <QProcess>
#include <QPushButton>
#include <QSettings>
#include <QTextBrowser>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include "platformtoolsdialog.h"
#include "updater.h"

namespace {
const QString kRepository = "https://github.com/coozoo/androidprocmon";
const QString kManual = "https://github.com/coozoo/androidprocmon/blob/main/docs/manual.md";
const QString kContributing = "https://github.com/coozoo/androidprocmon/blob/main/CONTRIBUTING.md";
const QString kIssues = "https://github.com/coozoo/androidprocmon/issues";
//to the README, which anyone can check, not to a fund: a link in the program could be swapped
const QString kSupportUkraine = "https://github.com/coozoo/androidprocmon#support-ukraine";
//settings of the update check
const char kCheckForUpdates[] = "updates/check";
const char kLastUpdateCheck[] = "updates/lastCheck";
const char kSkippedRelease[] = "updates/skipped";
}

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    settings_toolbutton=new QToolButton();
    settings_toolbutton->setIcon(QIcon(QPixmap(":/images/configuration.png")));
    settings_toolbutton->setToolTip(tr("Settings"));
    ui->mainToolBar->addWidget(settings_toolbutton);
    about_toolbutton=new QToolButton();
    about_toolbutton->setIcon(QIcon(QPixmap(":/images/info.png")));
    about_toolbutton->setToolTip(tr("Show about info"));
    ui->mainToolBar->addWidget(about_toolbutton);
    connect(about_toolbutton, &QToolButton::clicked, this, &MainWindow::aboutWindow);
    //create form with all elements and place it into groupbox
    form= new mainContainer(ui->groupBox);
    ui->gridLayout_4->addWidget(form);
    connect(settings_toolbutton,&QToolButton::clicked,this,&MainWindow::settingsWindow);

    QMenu *tools_menu = ui->menuBar->addMenu(tr("&Tools"));
    QAction *platformtools_action = tools_menu->addAction(QIcon::fromTheme("download", QIcon(":/images/green_connected.png")), tr("Get Android &platform-tools (adb)..."));
    platformtools_action->setObjectName("platformTools_action");
    connect(platformtools_action, &QAction::triggered, this, &MainWindow::getPlatformTools);
    QAction *wifi_action = tools_menu->addAction(QIcon::fromTheme("network-wireless"), tr("Connect over &Wi-Fi..."));
    wifi_action->setObjectName("wifi_action");
    connect(wifi_action, &QAction::triggered, this, [this] { form->adbViewer_cont->openWifiDialog(); });
    tools_menu->addSeparator();
    ScreenCaptureView *screen = form->adbViewer_cont->screenCaptureView;
    QAction *screenshot_action = tools_menu->addAction(tr("Take a &screenshot of the device"));
    screenshot_action->setObjectName("screenshot_action");
    screenshot_action->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S));
    connect(screenshot_action, &QAction::triggered, screen, &ScreenCaptureView::screenshot);
    QAction *record_action = tools_menu->addAction(tr("&Record the device's screen / stop"));
    record_action->setObjectName("recordScreen_action");
    record_action->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_R));
    connect(record_action, &QAction::triggered, screen, &ScreenCaptureView::toggleRecording);
    //the menu as the buttons: not without a device
    connect(tools_menu, &QMenu::aboutToShow, this, [screen, screenshot_action, record_action]()
    {
        screenshot_action->setEnabled(screen->screenshot_toolbutton->isEnabled());
        record_action->setEnabled(screen->record_toolbutton->isEnabled());
    });

    //Help menu (as in trackrideviz)
    QMenu *help_menu = ui->menuBar->addMenu(tr("&Help"));
    auto addLink = [this, help_menu](const QIcon &icon, const QString &text, const QString &url) {
        QAction *action = help_menu->addAction(icon, text);
        connect(action, &QAction::triggered, this, [url] { QDesktopServices::openUrl(QUrl(url)); });
    };
    addLink(QIcon::fromTheme("help-contents", QIcon(":/images/notepad.png")), tr("User &manual"), kManual);
    QAction *about_action = help_menu->addAction(QIcon(":/images/info.png"), tr("&About"));
    connect(about_action, &QAction::triggered, this, &MainWindow::aboutWindow);
    QAction *check_action = help_menu->addAction(QIcon::fromTheme("view-refresh", QIcon(":/images/refresh.png")), tr("Check for &updates..."));
    connect(check_action, &QAction::triggered, this, [this] { checkForUpdates(true); });
    m_updateAction = help_menu->addAction(QIcon::fromTheme("go-next", QIcon(":/images/right_green.png")), QString());
    m_updateAction->setVisible(false);
    connect(m_updateAction, &QAction::triggered, this, &MainWindow::showNewRelease);
    help_menu->addSeparator();
    addLink(QIcon::fromTheme("system-help"), tr("&Contributing"), kContributing);
    addLink(QIcon(":/images/alert.png"), tr("Report a &problem"), kIssues);
    addLink(QIcon(":/images/flag-ukraine.png"), tr("Support &Ukraine"), kSupportUkraine);
    help_menu->addSeparator();
    QAction *aboutqt_action = help_menu->addAction(tr("About &Qt"));
    connect(aboutqt_action, &QAction::triggered, qApp, &QApplication::aboutQt);

    // a newer release: a link in the status bar and an entry in Help, nothing that pops up
    m_releaseCheck = new ReleaseCheck(this);
    connect(m_releaseCheck, &ReleaseCheck::newer, this, [this](const ReleaseCheck::Release &release)
    {
        m_newRelease = release;
        const bool skipped = release.tag == QSettings().value(kSkippedRelease).toString();
        if (!skipped || m_updateAsked)
            {
                m_updateLabel->setText(QString("<a href=\"#\">%1</a>").arg(tr("Version %1 is available").arg(release.version)));
                m_updateLabel->show();
                m_updateAction->setText(tr("Update to version %1...").arg(release.version));
                m_updateAction->setVisible(true);
            }
        if (m_updateAsked)
            {
                showNewRelease();
            }
    });
    connect(m_releaseCheck, &ReleaseCheck::upToDate, this, [this]()
    {
        if (m_updateAsked)
            {
                QMessageBox::information(this, tr("Check for updates"),
                                         tr("This is the latest version, %1.").arg(qApp->property("appversion").toString()));
            }
    });
    connect(m_releaseCheck, &ReleaseCheck::failed, this, [this](const QString &why)
    {
        qCWarning(lcApp) << "update check:" << why;
        if (m_updateAsked)
            {
                QMessageBox::warning(this, tr("Check for updates"), tr("Could not find out about newer versions: %1").arg(why));
            }
    });
    m_updateLabel = new QLabel(this);
    m_updateLabel->setTextFormat(Qt::RichText);
    m_updateLabel->setToolTip(tr("What is new, and how to get it"));
    m_updateLabel->hide();
    connect(m_updateLabel, &QLabel::linkActivated, this, &MainWindow::showNewRelease);
    ui->statusBar->addPermanentWidget(m_updateLabel);
    m_adbMissingLabel = new QLabel(QString("<a href=\"#\">%1</a>").arg(tr("No adb found: get Android platform-tools")), this);
    m_adbMissingLabel->setObjectName("adbMissing_label");
    m_adbMissingLabel->setTextFormat(Qt::RichText);
    m_adbMissingLabel->setVisible(PlatformToolsDialog::adbMissing());
    connect(m_adbMissingLabel, &QLabel::linkActivated, this, &MainWindow::getPlatformTools);
    ui->statusBar->addPermanentWidget(m_adbMissingLabel);
    //what is wrong with adb or the device: on the left of the status bar rather than above the tabs
    ui->statusBar->addWidget(form->adbViewer_cont->deviceStatus_label, 1);
    // once a day, a while after the start: the window first
    QSettings s;
    const QDateTime lastCheck = s.value(kLastUpdateCheck).toDateTime();
    if (!ReleaseCheck::currentTag().isEmpty() && s.value(kCheckForUpdates, true).toBool()
            && (!lastCheck.isValid() || lastCheck.secsTo(QDateTime::currentDateTime()) > 20 * 3600))
        {
            QTimer::singleShot(8000, this, [this]() { checkForUpdates(false); });
        }

}

MainWindow::~MainWindow()
{
    about_toolbutton->deleteLater();
    delete form;
    delete ui;
}

void MainWindow::aboutWindow()
{
    //just for fun
    QMessageBox msgbox;

    msgbox.setIconPixmap(QPixmap(":/images/info.png").scaled(QSize(40,40)));
    msgbox.setWindowIcon(QPixmap(":/images/info.png").scaled(QSize(40,40)));
    msgbox.setWindowTitle(tr("About"));
    msgbox.setTextFormat(Qt::RichText);
    msgbox.setTextInteractionFlags(Qt::TextBrowserInteraction);
    msgbox.setText("<b>" + qApp->property("appname").toString() + " "
                   + qApp->property("appversion").toString() + "</b><br><br>"
                   + tr("Application targeted to make testers life easy :)<br>Monitor memory and CPU using top and dumpsys through ADB.<br>Log statistics to csv files, show charts etc...<br><br>")
                   + tr("Creator: ") + "Yuriy Kuzin<br>"
                   + tr("Compiled with QT: ") + QT_VERSION_STR + "<br>"
                   + tr("Runtime QT: ") + qVersion() +"<br>"
                   #if __GNUC__
                        + tr("Compiler GCC: ") + QString::number(__GNUC__) + "." + QString::number(__GNUC_MINOR__) + "." + QString::number(__GNUC_PATCHLEVEL__) + "<br>"
                        #if __MINGW32__
                            + tr("MinGW32: ") + QString::number(__MINGW32_MAJOR_VERSION) + "." + QString::number(__MINGW32_MINOR_VERSION) + "<br>"
                        #endif
                        #if __MINGW64__
                            + tr("MinGW64: ") + QString::number(__MINGW64_VERSION_MAJOR) + "." + QString::number(__MINGW64_VERSION_MINOR) + "<br>"
                        #endif
                   #endif
                   #if __clang__
                        + tr("Compiler clang: ") + QString::number(__clang_major__) + "." + QString::number(__clang_minor__) + "." + QString::number(__clang_patchlevel__)  + "<br>"
                   #endif
                   #if _MSC_VER
                        + tr("Compiler msvc: ") + QString::number(_MSC_FULL_VER) + " (build:" + QString::number(_MSC_BUILD) + ")<br>"
                   #endif
                   + tr("Project sources: ") + "<a href=\"" + kRepository + "\">" + kRepository + "</a><br><br>"
                   + "<img src=\":/images/flag-ukraine.png\" width=\"24\" height=\"16\"> "
                   + tr("<a href=\"%1\">Support Ukraine</a> in its fight for independence against the empire.").arg(kSupportUkraine) + "<br>");

    QRect widgetRect = ui->centralWidget->geometry();
    msgbox.exec();
    msgbox.move(ui->centralWidget->mapToGlobal(QPoint(widgetRect.center().x()-msgbox.geometry().height()/2,widgetRect.center().y()-msgbox.geometry().width()/2)));


}


void MainWindow::settingsWindow()
{
    SettingsWindow settings_window(this);
    connect(&settings_window,&SettingsWindow::settings_changed,form,&mainContainer::on_setting_changed);
    connect(&settings_window,&SettingsWindow::settings_changed,this,[this] { m_adbMissingLabel->setVisible(PlatformToolsDialog::adbMissing()); });
    settings_window.setWindowTitle("Settings");
    settings_window.setWindowIcon(QIcon(":/images/configuration.png"));
    settings_window.exec();
    disconnect(&settings_window);
}

void MainWindow::getPlatformTools()
{
    PlatformToolsDialog dialog(this);
    connect(&dialog, &PlatformToolsDialog::adbChanged, form, &mainContainer::on_setting_changed);
    connect(&dialog, &PlatformToolsDialog::adbChanged, m_adbMissingLabel, &QLabel::hide);
    dialog.exec();
}

void MainWindow::checkForUpdates(bool asked)
{
    if (ReleaseCheck::currentTag().isEmpty())
        {
            if (asked)
                {
                    QMessageBox::information(this, tr("Check for updates"),
                                             tr("This copy was not built for a release (it is a development build or a "
                                                "distribution's package), so it cannot tell how new it is. The releases are "
                                                "<a href=\"%1\">here</a>.").arg(ReleaseCheck::releasesPage().toString()));
                }
            return;
        }
    //the daily check running when the user asks: its answer is shown; the user's stays shown when the daily one comes
    m_updateAsked = asked || (m_updateAsked && m_releaseCheck->isChecking());
    QSettings().setValue(kLastUpdateCheck, QDateTime::currentDateTime());
    m_releaseCheck->check();
}

void MainWindow::showNewRelease()
{
    if (!m_newRelease.isValid())
        {
            return;
        }
    const ReleaseCheck::Release release = m_newRelease;
    QDialog dialog(this);
    dialog.setWindowTitle(tr("Version %1").arg(release.version));
    QVBoxLayout *layout = new QVBoxLayout(&dialog);
    QVersionNumber ours;
    QString ourBuild;
    ReleaseCheck::parseTag(ReleaseCheck::currentTag(), &ours, &ourBuild);
    const auto day = [](const QString &built) { return QDateTime::fromString(built, "yyyyMMddHHmm").date(); };
    QLabel *intro = new QLabel(tr("Version %1 of %2 is out, made on %3. This one is %4, of %5.")
                               .arg(release.version, qApp->property("appname").toString(),
                                    QLocale().toString(day(release.built), QLocale::ShortFormat), ours.toString(),
                                    QLocale().toString(day(ourBuild), QLocale::ShortFormat)), &dialog);
    intro->setWordWrap(true);
    layout->addWidget(intro);
    QTextBrowser *notes = new QTextBrowser(&dialog);
    notes->setOpenExternalLinks(true);
    notes->setMarkdown(release.notes.isEmpty() ? tr("No notes came with it.") : release.notes);
    layout->addWidget(notes, 1);
    QDialogButtonBox *buttons = new QDialogButtonBox(&dialog);
    // an AppImage and an installed copy replace themselves; the others are pointed to the page
    if (Updater::assetFor(release))
        {
            QPushButton *update = buttons->addButton(tr("Update now"), QDialogButtonBox::AcceptRole);
            update->setIcon(QIcon::fromTheme("go-next", QIcon(":/images/right_green.png")));
            update->setDefault(true);
            connect(update, &QPushButton::clicked, &dialog, [this, &dialog, release]()
            {
                dialog.accept();
                updateTo(release);
            });
        }
    QPushButton *page = buttons->addButton(tr("Open the release page"), QDialogButtonBox::AcceptRole);
    if (!Updater::assetFor(release))
        {
            page->setIcon(QIcon::fromTheme("go-next", QIcon(":/images/right_green.png")));
        }
    QPushButton *skip = buttons->addButton(tr("Skip this version"), QDialogButtonBox::DestructiveRole);
    buttons->addButton(tr("Later"), QDialogButtonBox::RejectRole);
    connect(page, &QPushButton::clicked, &dialog, [&dialog, release]()
    {
        QDesktopServices::openUrl(release.page.isValid() ? release.page : ReleaseCheck::releasesPage());
        dialog.accept();
    });
    connect(skip, &QPushButton::clicked, &dialog, [this, &dialog, release]()
    {
        // not shown again until a newer one comes
        QSettings().setValue(kSkippedRelease, release.tag);
        m_updateLabel->hide();
        m_updateAction->setVisible(false);
        dialog.reject();
    });
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);
    dialog.resize(560, 440);
    dialog.exec();
}

void MainWindow::updateTo(const ReleaseCheck::Release &release)
{
    const Updater::Next next = Updater::prepare(this, release);
    if (!next.isValid())
        {
            return;
        }
    if (Updater::kind() == Updater::Kind::AppImage)
        {
            m_updateLabel->hide();
            m_updateAction->setVisible(false);
            if (QMessageBox::question(this, tr("Update"), tr("Version %1 is in place. Restart now to use it?").arg(release.version))
                    != QMessageBox::Yes)
                {
                    ui->statusBar->showMessage(tr("Version %1 starts the next time the program does.").arg(release.version), 8000);
                    return;
                }
        }
    // the installer waits for the program to end; the window stays if the new version does not start
    if (!QProcess::startDetached(next.program, next.arguments))
        {
            QMessageBox::warning(this, tr("Update"), tr("Could not start %1. Start it by hand, or take the new version "
                                                        "from the release page.").arg(QDir::toNativeSeparators(next.program)));
            return;
        }
    close();
}
