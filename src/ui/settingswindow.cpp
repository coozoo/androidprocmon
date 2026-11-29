#include "settingswindow.h"
#include "ui_settingswindow.h"
#include "platformtoolsdialog.h"

SettingsWindow::SettingsWindow(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::SettingsWindow)
{
    ui->setupUi(this);
    connect(this,&SettingsWindow::accepted,this,&SettingsWindow::settingsSave);
    ui->statsdir_label->setVisible(false);
    ui->statsdir_lineEdit->setVisible(false);
    ui->statsdir_toolButton->setVisible(false);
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
    emit settings_changed();
    QMessageBox msgbox;
    msgbox.setIconPixmap(QPixmap(":/images/info.png").scaled(QSize(40, 40)));
    msgbox.setWindowIcon(QPixmap(":/images/info.png").scaled(QSize(40, 40)));
    msgbox.setWindowTitle(tr("Info"));
    msgbox.setText(tr("Saved"));
    QRect widgetRect = this->geometry();
    msgbox.move(this->parentWidget()->mapToGlobal(widgetRect.center()));
    msgbox.exec();

}

void SettingsWindow::on_browseadb_toolButton_clicked()
{
    QString fileName = QFileDialog::getOpenFileName(this, tr("Select adb"), "", tr("Files (adb*);;All Files (*)"));
    ui->adbPath_lineEdit->setText(fileName);
}
