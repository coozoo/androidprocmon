/* Author: Yuriy Kuzin
 * Logcat section: logcat of the device, coloured by level, with view filters (level, tag, app),
 * search, pause, and below it the matches of plain or regexp filters (saved in filters_list).
 */
#ifndef LOGCATVIEW_H
#define LOGCATVIEW_H

#include <QCheckBox>
#include <QComboBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QProcess>
#include <QSplitter>
#include <QTimer>
#include <QToolButton>
#include "adbclient.h"
#include "apppaths.h"
#include "logcatentry.h"

class LogcatHighlighter;

class LogcatView : public QGroupBox
{
    Q_OBJECT
public:
    explicit LogcatView(AdbClient *adbClient, QWidget *parent = nullptr);
    ~LogcatView();

    //lines kept (and shown at most): the "logcat/maxLines" setting
    static int maxLines();

    //logcat section
    QProcess *proc;
    QCheckBox *logcatEnable_checkbox;
    QComboBox *buffer_combobox;
    QComboBox *level_combobox;
    QLineEdit *tag_lineedit;
    QLineEdit *app_lineedit;
    QLineEdit *search_lineedit;
    QToolButton *searchPrevious_toolbutton;
    QToolButton *searchNext_toolbutton;
    QToolButton *pause_toolbutton;
    QToolButton *clearView_toolbutton;
    QToolButton *clearDevice_toolbutton;
    QToolButton *save_toolbutton;
    QCheckBox *showFilterSection_checkbox;
    QToolButton *focus_toolbutton;
    //in the corner of the log in focus mode: the controls back
    QToolButton *unfocus_toolbutton;
    QWidget *controls_widget;
    QSplitter *panes_splitter;
    QPlainTextEdit *logcatAllResultADB_plaintextedit;
    QWidget *filterSection_widget;
    QPlainTextEdit *logcatFiltered_plaintextedit;
    QComboBox *filterCondition_combobox;
    QToolButton *rememberFilter_toolbutton;
    QToolButton *deleteFilter_toolbutton;
    QCheckBox *useRegexp_checkbox;
    QCheckBox *enableFilter_checkbox;
    void updateFilters();
    void startlogcat();

    //functions to write history (commands and regexp) into file
    QString ReadFullFile(QString strPath);

    //the folder of this run (where "Save" puts the log)
    void setSessionFolder(const QString &folder) { sessionFolder = folder; }
    //the lines the view has (whatever its filter shows)
    int bufferedLines() const { return int(lines.size()); }
    bool isPaused() const;

public slots:
    //device of the device list: logcat closes, and starts again if enabled
    void deviceChanged(const QString &newSerial);
    //the line limit from the settings
    void applySettings();
    void setFocusMode(bool focus);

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

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    //a line into the buffer, and into the view when the filter keeps it (not while paused)
    void addLines(const QStringList &newLines);
    //lines appended to the view, the ones the filter keeps (entries: the lines parsed, when they are)
    void showLines(const QStringList &newLines, const QList<Logcat::Entry> &entries = {});
    //the view drawn again from the buffer (after the filter changed, or a pause ended)
    void redraw();
    void updateViewFilter();
    void find(bool backwards);
    void resolveApp();
    void followApp(const QList<Logcat::Entry> &entries);
    void updateAppToolTip();
    void restartLogcat();
    void saveView();
    void placeUnfocusButton();

    AdbClient *adb;
    QString serial;
    QString sessionFolder;
    QString filters_list_filepath = AppPaths::configDir();
    const QString filter_list_id = "filter_list_id";
    QStringList lines;
    Logcat::Filter viewFilter;
    LogcatHighlighter *highlighter;
    //the app's processes found again now and then (it can start again with another pid)
    QTimer appTimer;
    //the followed app's processes running now (the filter keeps the earlier ones too)
    QSet<int> appRunning;
    QTimer searchTimer;
    //the tag filter is applied once the typing stops (every key drew the whole buffer again)
    QTimer tagTimer;
    //the filter the view was drawn with: the same again draws nothing
    Logcat::Filter drawnFilter;
    //lines that came while paused (shown when it goes on), and whether the filter changed meanwhile
    int linesWhilePaused = 0;
    bool filterChangedWhilePaused = false;
    //maxLines(), read when the settings change (not on every chunk)
    int lineLimit = maxLines();
    //logcat is closed to be started again
    bool restarting = false;
};

#endif // LOGCATVIEW_H
