/* Author: Yuriy Kuzin
 * Logcat section: logcat of the device with plain or regexp filters (saved in filters_list)
 */
#ifndef LOGCATVIEW_H
#define LOGCATVIEW_H

#include <QCheckBox>
#include <QComboBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QPlainTextEdit>
#include <QProcess>
#include <QSpacerItem>
#include <QToolButton>
#include "adbclient.h"
#include "apppaths.h"

class LogcatView : public QGroupBox
{
    Q_OBJECT
public:
    explicit LogcatView(AdbClient *adbClient, QWidget *parent = nullptr);
    ~LogcatView();

    //logcat section
    QProcess *proc;
    QCheckBox *logcatEnable_checkbox;
    QCheckBox *showFilterSection_checkbox;
    QPlainTextEdit *logcatAllResultADB_plaintextedit;
    QPlainTextEdit *logcatFiltered_plaintextedit;
    QComboBox *filterCondition_combobox;
    QToolButton *rememberFilter_toolbutton;
    QToolButton *deleteFilter_toolbutton;
    QCheckBox *useRegexp_checkbox;
    QCheckBox *enableFilter_checkbox;
    QSpacerItem *top_spacer;
    QSpacerItem *regexp_spacer;
    QGridLayout *topLogcat_gridlayout;
    QGridLayout *regexpLogcat_gridlayout;
    void updateFilters();
    void startlogcat();

    //functions to write history (commands and regexp) into file
    QString ReadFullFile(QString strPath);

public slots:
    //device of the device list: logcat closes, and starts again if enabled
    void deviceChanged(const QString &newSerial);

signals:
    void regexpMessageReceived(QString payLoad);

private slots:
    void on_logcatEnable_checkbox_clicked();
    void on_showFilterSection_checkbox_clicked();
    void on_rememberFilter_toolbutton_clicked();
    void on_deleteFilter_toolbutton_clicked();
    void on_filterCondition_combobox_currentIndexChanged(int index);
    void on_proc_closed(int reason);
    void on_proc_started();
    void updateText();
    void on_RewriteFullFileSignal(QString strPath, QString appendString);

private:
    AdbClient *adb;
    QString serial;
    QString filters_list_filepath = AppPaths::configDir();
    const QString filter_list_id = "filter_list_id";
};

#endif // LOGCATVIEW_H
