#include "settingswindow.h"
#include "ui_settingswindow.h"
#include "platformtoolsdialog.h"
#include "apppaths.h"
#include "savedtoast.h"
#include "logcatview.h"

SettingsWindow::SettingsWindow(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::SettingsWindow)
{
    ui->setupUi(this);
    connect(this,&SettingsWindow::accepted,this,&SettingsWindow::settingsSave);
    //where csv logs and saved charts go: empty is the default
    ui->statsdir_label->setText(tr("Data folder:"));
    ui->statsdir_lineEdit->setPlaceholderText(QDir::toNativeSeparators(AppPaths::defaultStatsDir()));
    ui->statsdir_lineEdit->setText(QDir::toNativeSeparators(s.value("statsDir").toString()));
    ui->statsdir_lineEdit->setToolTip(tr("Where csv logs and saved charts go (a folder for each run). Empty: %1")
                                      .arg(QDir::toNativeSeparators(AppPaths::defaultStatsDir())));
    connect(ui->statsdir_toolButton, &QToolButton::clicked, this, [this]()
    {
        const QString start = ui->statsdir_lineEdit->text().isEmpty() ? AppPaths::statsDir() : ui->statsdir_lineEdit->text();
        const QString folder = QFileDialog::getExistingDirectory(this, tr("Data folder"), start);
        if (!folder.isEmpty())
            {
                ui->statsdir_lineEdit->setText(QDir::toNativeSeparators(folder));
            }
    });
    if(s.contains("adbPath"))
    {
        ui->enableCustomadb_checkBox->click();
        ui->adbPath_lineEdit->setText(s.value("adbPath").toString());
    }
    connect(ui->downloadadb_pushButton, &QPushButton::clicked, this, [this]
    {
        PlatformToolsDialog dialog(this);
        connect(&dialog, &PlatformToolsDialog::adbChanged, this, [this](const QString &adb)
        {
            //already saved by the dialog, and used at once
            ui->enableCustomadb_checkBox->setChecked(true);
            ui->adbPath_lineEdit->setEnabled(true);
            ui->browseadb_toolButton->setEnabled(true);
            ui->adbPath_lineEdit->setText(adb);
            emit settings_changed();
        });
        dialog.exec();
    });
    ui->checkUpdates_checkBox->setChecked(s.value("updates/check", true).toBool());
    ui->logcatLines_spinBox->setValue(LogcatView::maxLines());
    //browseadb_toolButton: on_browseadb_toolButton_clicked is connected by name (setupUi)

}

SettingsWindow::~SettingsWindow()
{
    delete ui;
}

void SettingsWindow::settingsSave()
{

    if(ui->enableCustomadb_checkBox->isChecked())
    {
        s.setValue("adbPath",ui->adbPath_lineEdit->text());
    }
    else
    {
        s.remove("adbPath");
    }
    s.setValue("updates/check", ui->checkUpdates_checkBox->isChecked());
    s.setValue("logcat/maxLines", ui->logcatLines_spinBox->value());
    const QString dataFolder = QDir::fromNativeSeparators(ui->statsdir_lineEdit->text().trimmed());
    if (dataFolder.isEmpty())
        {
            s.remove("statsDir");
        }
    else
        {
            s.setValue("statsDir", dataFolder);
        }
    emit settings_changed();
    //no window to click away: a notice that fades by itself
    notify::showSavedToast(parentWidget() ? parentWidget() : this, tr("Settings saved"));
}

void SettingsWindow::on_browseadb_toolButton_clicked()
{
    QString fileName = QFileDialog::getOpenFileName(this, tr("Select adb"), "", tr("Files (adb*);;All Files (*)"));
    ui->adbPath_lineEdit->setText(fileName);
}
