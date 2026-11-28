/* Author: Yuriy Kuzin
 * genarated by qt just a few strings are mine
 */
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QDesktopServices>
#include <QMenu>
#include <QUrl>

namespace {
const QString kRepository = "https://github.com/coozoo/androidprocmon";
const QString kManual = "https://github.com/coozoo/androidprocmon#how-to-use-it";
const QString kContributing = "https://github.com/coozoo/androidprocmon#contributing";
const QString kIssues = "https://github.com/coozoo/androidprocmon/issues";
//to the README, which anyone can check, not to a fund: a link in the program could be swapped
const QString kSupportUkraine = "https://github.com/coozoo/androidprocmon#support-ukraine";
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

    //Help menu (as in trackrideviz)
    QMenu *help_menu = ui->menuBar->addMenu(tr("&Help"));
    auto addLink = [this, help_menu](const QIcon &icon, const QString &text, const QString &url) {
        QAction *action = help_menu->addAction(icon, text);
        connect(action, &QAction::triggered, this, [url] { QDesktopServices::openUrl(QUrl(url)); });
    };
    addLink(QIcon::fromTheme("help-contents", QIcon(":/images/notepad.png")), tr("User &manual"), kManual);
    QAction *about_action = help_menu->addAction(QIcon(":/images/info.png"), tr("&About"));
    connect(about_action, &QAction::triggered, this, &MainWindow::aboutWindow);
    help_menu->addSeparator();
    addLink(QIcon::fromTheme("system-help"), tr("&Contributing"), kContributing);
    addLink(QIcon(":/images/alert.png"), tr("Report a &problem"), kIssues);
    addLink(QIcon(":/images/flag-ukraine.png"), tr("Support &Ukraine"), kSupportUkraine);
    help_menu->addSeparator();
    QAction *aboutqt_action = help_menu->addAction(tr("About &Qt"));
    connect(aboutqt_action, &QAction::triggered, qApp, &QApplication::aboutQt);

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
    SettingsWindow settings_window;
    connect(&settings_window,&SettingsWindow::settings_changed,form,&mainContainer::on_setting_changed);
    settings_window.setWindowTitle("Settings");
    settings_window.setWindowIcon(QIcon(":/images/configuration.png"));
    settings_window.exec();
    disconnect(&settings_window);
}
