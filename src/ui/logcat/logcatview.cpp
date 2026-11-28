/* Author: Yuriy Kuzin
 * Logcat section: logcat of the device with plain or regexp filters (saved in filters_list)
 */
#include "logcatview.h"

#include <QCompleter>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLineEdit>
#include <QSettings>
#include <QTextStream>
#include "parsers.h"
#include "textfile.h"

LogcatView::LogcatView(AdbClient *adbClient, QWidget *parent) : QGroupBox(parent), adb(adbClient)
{
    QSettings s;
    //checkbox to start or stop logcat
    logcatEnable_checkbox = new QCheckBox();
    logcatEnable_checkbox->setObjectName("logcatEnableCheck");
    logcatEnable_checkbox->setText(tr("Enable"));
    logcatEnable_checkbox->setToolTip(tr("Start/Stop logcat"));
    //show hide filter selection
    showFilterSection_checkbox = new QCheckBox();
    showFilterSection_checkbox->setObjectName("logcatShowFilterCheck");
    showFilterSection_checkbox->setText(tr("Hide filter section"));
    showFilterSection_checkbox->setToolTip(tr("Hide filter section"));
    //results of logcat
    logcatAllResultADB_plaintextedit = new QPlainTextEdit();
    logcatAllResultADB_plaintextedit->setObjectName("logcatAllText");
    //results of filtered logcat
    logcatFiltered_plaintextedit = new QPlainTextEdit();
    logcatFiltered_plaintextedit->setObjectName("logcatFilteredText");
    logcatFiltered_plaintextedit->setVisible(true);
    top_spacer = new QSpacerItem(10, 10, QSizePolicy::Maximum, QSizePolicy::Minimum);
    regexp_spacer = new QSpacerItem(10, 10, QSizePolicy::Maximum, QSizePolicy::Minimum);
    //chekcbox to enable filtering
    enableFilter_checkbox = new QCheckBox();
    enableFilter_checkbox->setObjectName("logcatFilterEnableCheck");
    enableFilter_checkbox->setToolTip(tr("Start match monitoring"));
    enableFilter_checkbox->setText(tr("Enable"));
    //combobox with filters (regexp or simple)
    filterCondition_combobox = new QComboBox();
    filterCondition_combobox->setObjectName("logcatFilterCombo");
    filterCondition_combobox->setEditable(true);
    QCompleter* completer = new QCompleter(filterCondition_combobox);
    completer->setCompletionMode(QCompleter::PopupCompletion);
    completer->setCaseSensitivity(Qt::CaseInsensitive);
    filterCondition_combobox->setCompleter(completer);
    filterCondition_combobox->setDuplicatesEnabled(false);
    filterCondition_combobox->setInsertPolicy(QComboBox::NoInsert);
    //shows if condition inside is regexp
    useRegexp_checkbox = new QCheckBox();
    useRegexp_checkbox->setObjectName("logcatRegexpCheck");
    useRegexp_checkbox->setChecked(true);
    useRegexp_checkbox->setText(tr("RegExp"));
    useRegexp_checkbox->setToolTip(tr("Use regexp"));
    //fill out combobox with filters from file
    QFile file(filters_list_filepath + "/filters_list");
    QDir().mkpath(filters_list_filepath) ;
    if (!QFileInfo::exists(filters_list_filepath + "/filters_list"))
        {
            QFile::copy(":/filters_list", filters_list_filepath + "/filters_list");
            QFile(filters_list_filepath + "/filters_list").setPermissions(QFile::WriteUser | QFile::WriteOwner | QFile::WriteGroup | QFile::ReadUser | QFile::ReadOwner | QFile::ReadGroup);
        }
    QString filtersList = ReadFullFile("filters_list");
    foreach (QString string, filtersList.split("\n"))
        {
            if (string != "")
                {
                    filterCondition_combobox->addItem(string.split(",")[0], QVariant(string.split(",")[1]));
                }
        }
    bool filter_index_ok;
    int filter_index_id = s.value(filter_list_id).toInt(&filter_index_ok);
    if (filter_index_ok)
        {
            filterCondition_combobox->setCurrentIndex(filter_index_id);
         on_filterCondition_combobox_currentIndexChanged(filterCondition_combobox->currentIndex());
        }

    //button to save current filter
    rememberFilter_toolbutton = new QToolButton();
    rememberFilter_toolbutton->setToolTip(tr("Save filter"));
    rememberFilter_toolbutton->setIcon(QIcon(QPixmap(":/images/disc-floopy.png")));
    //button to delete current filter
    deleteFilter_toolbutton = new QToolButton();
    deleteFilter_toolbutton->setToolTip(tr("Delete current filter from saved"));
    deleteFilter_toolbutton->setIcon(QIcon(QPixmap(":/images/remove.png")));


    //logcat section composing
    QGridLayout *logcat_gridlayout = new QGridLayout();
    topLogcat_gridlayout = new QGridLayout();
    regexpLogcat_gridlayout = new QGridLayout();
    setLayout(logcat_gridlayout);
    topLogcat_gridlayout->addWidget(logcatEnable_checkbox, 0, 0);
    topLogcat_gridlayout->addWidget(showFilterSection_checkbox, 0, 1);
    topLogcat_gridlayout->addItem(top_spacer, 0, 2, 1, 2);
    logcat_gridlayout->addLayout(topLogcat_gridlayout, 0, 0);
    logcat_gridlayout->addWidget(logcatAllResultADB_plaintextedit, 1, 0);
    regexpLogcat_gridlayout->addWidget(enableFilter_checkbox, 0, 0);
    regexpLogcat_gridlayout->addWidget(filterCondition_combobox, 0, 1, 1, 2);
    regexpLogcat_gridlayout->addWidget(rememberFilter_toolbutton, 0, 3);
    regexpLogcat_gridlayout->addWidget(deleteFilter_toolbutton, 0, 4);
    regexpLogcat_gridlayout->addWidget(useRegexp_checkbox, 0, 5);
    logcat_gridlayout->addLayout(regexpLogcat_gridlayout, 2, 0);
    logcat_gridlayout->addItem(regexp_spacer, 2, 4);
    logcat_gridlayout->addWidget(logcatFiltered_plaintextedit, 3, 0);

    //logcat
    proc = new QProcess();

    //on logcat stopped and started
    connect(proc, SIGNAL(finished(int)), this, SLOT(on_proc_closed(int)));
    connect(proc, SIGNAL(started()), this, SLOT(on_proc_started()));

    //not using anymore
    //connect(proc, SIGNAL(readyReadStandardError()), this, SLOT(updateError()));
    //connect(proc, SIGNAL(readyReadStandardOutput()), this, SLOT(updateText()));

    //on logcat received text
    connect(proc, SIGNAL(readyRead()), this, SLOT(updateText()));

    //enable logcat
    connect(logcatEnable_checkbox, SIGNAL(clicked()), this, SLOT(on_logcatEnable_checkbox_clicked()));
    //show hide filter section
    connect(showFilterSection_checkbox, SIGNAL(clicked()), this, SLOT(on_showFilterSection_checkbox_clicked()));
    //on save filter action
    connect(rememberFilter_toolbutton, SIGNAL(clicked()), this, SLOT(on_rememberFilter_toolbutton_clicked()));
    //catch enter and connect it on save filter action
    connect(filterCondition_combobox->lineEdit(), SIGNAL(returnPressed()), this, SLOT(on_rememberFilter_toolbutton_clicked()));
    //on delete filter action
    connect(deleteFilter_toolbutton, SIGNAL(clicked()), this, SLOT(on_deleteFilter_toolbutton_clicked()));
    //filter changed
    connect(filterCondition_combobox, SIGNAL(currentIndexChanged(int)), this, SLOT(on_filterCondition_combobox_currentIndexChanged(int)));
}

/*everything should be killed hope I didn't miss something*/
LogcatView::~LogcatView()
{
    logcatFiltered_plaintextedit->deleteLater();
    if (proc->processId() > 0)
        {
            proc->close();
            proc->deleteLater();
        }
}

/* device changed (adbViewer device list)
 * close logcat process
 * and restart logcat process if checkbox activted
 */
void LogcatView::deviceChanged(const QString &newSerial)
{
    serial = newSerial;
    if (proc->isOpen())
        {
            proc->close();
        }
    if (logcatEnable_checkbox->isChecked())
        {
            startlogcat();
        }
}

/*Slot if logcat checkbox marked call start function if no - close process*/
void LogcatView::on_logcatEnable_checkbox_clicked()
{
    if (logcatEnable_checkbox->isChecked())
        {
            startlogcat();
        }
    else
        {
            proc->close();
        }

}

/* Slot on logcat process closed */
void LogcatView::on_proc_closed(int reason)
{
    QTextStream cout(stdout);
    cout << reason << Qt::endl;
    if (proc->isOpen())
        {
            proc->close();
        }
    logcatFiltered_plaintextedit->appendPlainText("####### Adb closed " + QString::number(reason) + " #######");
    logcatAllResultADB_plaintextedit->appendPlainText("####### Adb closed " + QString::number(reason) + " #######");
    logcatEnable_checkbox->setChecked(false);
}

/* Slot on logcat started */
void LogcatView::on_proc_started()
{
    if (serial != "")
        {
            logcatFiltered_plaintextedit->appendPlainText("####### New connection established to: " + serial + " #######");
            logcatAllResultADB_plaintextedit->appendPlainText("####### New connection established to: " + serial + " #######");
        }
}

/* simply function to start logcat  */
void LogcatView::startlogcat()
{
//later i will add this possibility
//    The priority is one of the following character values, ordered from lowest to highest priority:
//    V — Verbose (lowest priority)
//    D — Debug
//    I — Info (default priority)
//    W — Warning
//    E — Error
//    F — Fatal
//    S — Silent (highest priority, on which nothing is ever printed)
    if (proc->processId() == 0)
        {
            qDebug()<<adb->binary()<< "-s" << serial << "logcat";
            proc->start(adb->binary(), QStringList() << "-s" << serial << "logcat");
        }
}

/* function to capture logcat output and handle filters
 * maybe it can be extended later with highlighting
 */
void LogcatView::updateText()
{
    //QString appendText(proc->readAll());
    QList<QByteArray> rawLines;
    while (proc->canReadLine())
        {
            rawLines.append(proc->readLine());
        }
    parsers::LogcatChunk chunk = parsers::filterLogcatLines(rawLines, enableFilter_checkbox->isChecked(), useRegexp_checkbox->isChecked(), filterCondition_combobox->currentText());

    logcatAllResultADB_plaintextedit->appendPlainText(chunk.appendText);
    if (chunk.simpleMatchesHtml != "")
        {
            logcatFiltered_plaintextedit->appendHtml(chunk.simpleMatchesHtml);
        }
    for (int i = 0; i < chunk.regexpMatchesHtml.count(); i++)
        {
            logcatFiltered_plaintextedit->appendHtml(chunk.regexpMatchesHtml[i]);
            emit regexpMessageReceived(chunk.regexpPayloads[i]);
        }
}

/* Function to read full file
 * strPath - path start from application dir
 * return: file contents or empty
 */
QString LogcatView::ReadFullFile(QString strPath)
{
    return TextFile::read(filters_list_filepath + "/" + strPath);
}

/* slot to write custom string into custom file (file wil be overrided)
 * strPath - file path
 * appendString - string to append (can contain multiline)
 */
void LogcatView::on_RewriteFullFileSignal(QString strPath, QString appendString)
{
    TextFile::rewrite(filters_list_filepath + "/" + strPath, appendString);
}

/* Slot on remember current filter button clicked
 * add to filter combobox list and rewrite file with values
 */
void LogcatView::on_rememberFilter_toolbutton_clicked()
{
    QString currenttext = filterCondition_combobox->currentText();
    int testindex = 0;
    testindex = filterCondition_combobox->findText(currenttext);
    if (testindex == -1)
        {
            filterCondition_combobox->addItem(currenttext, QVariant(useRegexp_checkbox->isChecked()));
            //select just added item
            int index = 0;
            index =  filterCondition_combobox->findText(currenttext);
            QTextStream cout(stdout);
            cout << "selection comboBox_env: " + QString::number(index) << Qt::endl;
            if (index != -1)     // -1 for not found
                {

                    filterCondition_combobox->setCurrentIndex(index);
                    useRegexp_checkbox->setChecked(filterCondition_combobox->currentData().toBool());
                }
            else
                {
                    QTextStream cout(stdout);
                    cout << "index not found!!!" << Qt::endl;
                }

        }
    else if (testindex != -1 && filterCondition_combobox->itemData(testindex).toBool() != useRegexp_checkbox->isChecked())
        {
            filterCondition_combobox->setItemData(testindex, QVariant(useRegexp_checkbox->isChecked()));
        }
    updateFilters();

}

/* Slot on remove current filter button clicked
 * remove filter from combobox list and rewrite file with values
 */
void LogcatView::on_deleteFilter_toolbutton_clicked()
{
    //yes it's possible to remove by index, but I prefer behavior when it's deleted by text
    //so when you edit data you will delete exectly what you type or select
    QString currenttext = filterCondition_combobox->currentText();
    int index = 0;
    index =  filterCondition_combobox->findText(currenttext);
    QTextStream cout(stdout);
    cout << "selection comboBox_env: " + QString::number(index) << Qt::endl;
    if (index != -1)     // -1 for not found
        {

            filterCondition_combobox->removeItem(index);
        }
    else
        {
            QTextStream cout(stdout);
            cout << "index not found!!!" << Qt::endl;
        }
    updateFilters();

}

/* Function to update filters in file
 */
void LogcatView::updateFilters()
{
    QString saveItems = "";
    for (int i = 0; i < filterCondition_combobox->count(); i++)
        {
            saveItems = saveItems + filterCondition_combobox->itemText(i) + "," + ((filterCondition_combobox->itemData(i).toBool()) ? QString("true") : QString("false")) + "\n";
        }
    QTextStream cout(stdout);
    cout << saveItems << Qt::endl;
    on_RewriteFullFileSignal("filters_list", saveItems);
}

/* slot on filter combobox inex changed
 * read if regexp and set checkbox accordingly
*/
void LogcatView::on_filterCondition_combobox_currentIndexChanged(int index)
{
    QSettings s;
    s.setValue(filter_list_id, index);
    useRegexp_checkbox->setChecked(filterCondition_combobox->currentData().toBool());
}

/* Hide show filter section
 * yeah I know it would me much more smarter to put all elements onto some widget
 * but i've did as I did
 */
void LogcatView::on_showFilterSection_checkbox_clicked()
{

    if (showFilterSection_checkbox->isChecked())
        {
            logcatFiltered_plaintextedit->setVisible(false);
            filterCondition_combobox->setVisible(false);
            rememberFilter_toolbutton->setVisible(false);
            deleteFilter_toolbutton->setVisible(false);
            useRegexp_checkbox->setVisible(false);
            enableFilter_checkbox->setVisible(false);
            showFilterSection_checkbox->setText(tr("Show filter section"));

        }
    else
        {
            logcatFiltered_plaintextedit->setVisible(true);
            filterCondition_combobox->setVisible(true);
            rememberFilter_toolbutton->setVisible(true);
            deleteFilter_toolbutton->setVisible(true);
            useRegexp_checkbox->setVisible(true);
            enableFilter_checkbox->setVisible(true);
            showFilterSection_checkbox->setText(tr("Hide filter section"));
        }
}
