/* Author: Yuriy Kuzin
 * Logcat section: logcat of the device with view filters and search, plus plain or regexp filters (saved in filters_list)
 */
#include "logcatview.h"
#include "apmlog.h"

#include <algorithm>

#include <QCompleter>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QEvent>
#include <QFile>
#include <QFileInfo>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QRegularExpression>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QScrollBar>
#include <QSettings>
#include <QShortcut>
#include <QStyle>
#include <QTextCursor>
#include <QVBoxLayout>
#include <memory>
#include "logcathighlighter.h"
#include "shellquote.h"
#include "parsers.h"
#include "processactions.h"
#include "savedtoast.h"
#include "textfile.h"

namespace {
const char kMaxLinesSetting[] = "logcat/maxLines";
const int kDefaultMaxLines = 50000;
//the app followed is not running: a pid no line has, so nothing of it is shown
const int kNotRunning = -2;

QToolButton *toolButton(const QString &objectName, const QIcon &icon, const QString &text, const QString &toolTip)
{
    auto *button = new QToolButton();
    button->setObjectName(objectName);
    button->setIcon(icon);
    button->setText(text);
    button->setToolTip(toolTip);
    button->setAutoRaise(true);
    return button;
}

/* keeps a log view at its end while it is there: from the first lines on, also when the text
 * comes while the view is hidden or not laid out yet (QPlainTextEdit follows only when visible
 * and already at the bottom). Scrolled up, it stays; back at the bottom, it follows again.
 */
void followEnd(QPlainTextEdit *edit)
{
    QScrollBar *bar = edit->verticalScrollBar();
    auto following = std::make_shared<bool>(true);
    auto moving = std::make_shared<bool>(false);
    QObject::connect(bar, &QScrollBar::valueChanged, edit, [bar, following, moving](int value) {
        if (!*moving)
            {
                *following = value >= bar->maximum();
            }
    });
    QObject::connect(bar, &QScrollBar::rangeChanged, edit, [bar, following, moving](int, int maximum) {
        //cleared, or shorter than the view: at the end again
        if (*following || bar->value() >= maximum)
            {
                *following = true;
                *moving = true;
                bar->setValue(maximum);
                *moving = false;
            }
    });
}

/* lines of html, each its own line of the view as appendHtml() makes it, appended in one go:
 * one appendHtml for each was laid out and scrolled every time
 */
void appendHtmlLines(QPlainTextEdit *edit, const QStringList &html)
{
    QTextDocument *document = edit->document();
    const int limit = document->maximumBlockCount();
    if (limit > 0 && document->blockCount() + html.size() > limit)
        {
            //lines dropped at the top: appendHtml() keeps the view on the lines it showed
            for (const QString &line : html)
                {
                    edit->appendHtml(line);
                }
            return;
        }
    if (html.isEmpty())
        {
            return;
        }
    //at the end, it stays there (as with appendHtml())
    QScrollBar *bar = edit->verticalScrollBar();
    const bool atEnd = edit->isVisible() && bar->value() >= bar->maximum();
    //the formats appendHtml() gives every line: the view's cursor's before the first one
    const QTextBlockFormat blockFormat = edit->textCursor().blockFormat();
    const QTextCharFormat charFormat = edit->textCursor().charFormat();
    //at the end (setPosition: movePosition() lays the last line out to know its x)
    QTextCursor cursor(document);
    cursor.setPosition(document->characterCount() - 1);
    cursor.beginEditBlock();
    for (const QString &line : html)
        {
            if (!document->isEmpty())
                {
                    cursor.insertBlock(blockFormat, charFormat);
                }
            else
                {
                    cursor.setCharFormat(charFormat);
                }
            cursor.insertHtml(line);
        }
    cursor.endEditBlock();
    //as appendHtml() leaves it (with a selection that would colour the selected text)
    if (!edit->textCursor().hasSelection())
        {
            edit->setCurrentCharFormat(charFormat);
        }
    if (atEnd)
        {
            bar->setValue(bar->maximum());
        }
}
}

int LogcatView::maxLines()
{
    return qBound(1000, QSettings().value(kMaxLinesSetting, kDefaultMaxLines).toInt(), 1000000);
}

LogcatView::LogcatView(AdbClient *adbClient, QWidget *parent) : QGroupBox(parent), adb(adbClient)
{
    QSettings s;
    QStyle *st = style();

    //one row of controls
    //checkbox to start or stop logcat
    logcatEnable_checkbox = new QCheckBox();
    logcatEnable_checkbox->setObjectName("logcatEnableCheck");
    logcatEnable_checkbox->setText(tr("Enable"));
    logcatEnable_checkbox->setToolTip(tr("Start/Stop logcat"));
    buffer_combobox = new QComboBox();
    buffer_combobox->setObjectName("logcatBufferCombo");
    buffer_combobox->setToolTip(tr("Which of the device's logs (logcat -b)"));
    buffer_combobox->addItem(tr("Default logs"), QString());
    buffer_combobox->addItem(tr("All logs"), "all");
    for (const char *name : {"main", "system", "crash", "events", "radio"})
        {
            buffer_combobox->addItem(QString::fromLatin1(name), QString::fromLatin1(name));
        }
    level_combobox = new QComboBox();
    level_combobox->setObjectName("logcatLevelCombo");
    level_combobox->setToolTip(tr("Lines from this level up"));
    const QList<QPair<QString, QChar>> levels{{tr("Verbose"), 'V'}, {tr("Debug"), 'D'}, {tr("Info"), 'I'},
                                               {tr("Warning"), 'W'}, {tr("Error"), 'E'}, {tr("Fatal"), 'F'}};
    for (const auto &level : levels)
        {
            level_combobox->addItem(level.first, QString(level.second));
        }
    tag_lineedit = new QLineEdit();
    tag_lineedit->setObjectName("logcatTagEdit");
    tag_lineedit->setPlaceholderText(tr("Tags"));
    tag_lineedit->setToolTip(tr("Only these tags (a part is enough), separated by commas"));
    tag_lineedit->setClearButtonEnabled(true);
    tag_lineedit->setMaximumWidth(160);
    app_lineedit = new QLineEdit();
    app_lineedit->setObjectName("logcatAppEdit");
    app_lineedit->setPlaceholderText(tr("App or PID"));
    app_lineedit->setToolTip(tr("Only this app (its package name) or these PIDs; Enter"));
    app_lineedit->setClearButtonEnabled(true);
    app_lineedit->setMaximumWidth(200);
    search_lineedit = new QLineEdit();
    search_lineedit->setObjectName("logcatSearchEdit");
    search_lineedit->setPlaceholderText(tr("Search"));
    search_lineedit->setToolTip(tr("Marked in the log; Enter: next, Shift+Enter: previous (Ctrl+F)"));
    search_lineedit->setClearButtonEnabled(true);
    search_lineedit->setMaximumWidth(200);
    searchPrevious_toolbutton = toolButton("logcatSearchPrevButton", st->standardIcon(QStyle::SP_ArrowUp), tr("Previous"), tr("Previous"));
    searchNext_toolbutton = toolButton("logcatSearchNextButton", st->standardIcon(QStyle::SP_ArrowDown), tr("Next"), tr("Next"));
    pause_toolbutton = toolButton("logcatPauseButton", st->standardIcon(QStyle::SP_MediaPause), tr("Pause"),
                                  tr("Pause the view (lines are kept and come when it goes on)"));
    pause_toolbutton->setCheckable(true);
    clearView_toolbutton = toolButton("logcatClearViewButton", QIcon(QPixmap(":/images/cleaning.png")), tr("Clear"), tr("Clear the view"));
    clearDevice_toolbutton = toolButton("logcatClearDeviceButton", QIcon::fromTheme("edit-delete", style()->standardIcon(QStyle::SP_TrashIcon)), tr("Clear device log"),
                                        tr("Clear the device's log (logcat -c)"));
    save_toolbutton = toolButton("logcatSaveButton", QIcon(QPixmap(":/images/disc-floopy.png")), tr("Save"),
                                 tr("Save the lines shown to a file in the data folder"));
    //show hide filter selection
    showFilterSection_checkbox = new QCheckBox();
    showFilterSection_checkbox->setObjectName("logcatShowFilterCheck");
    showFilterSection_checkbox->setText(tr("Hide filter section"));
    showFilterSection_checkbox->setToolTip(tr("Hide filter section"));
    focus_toolbutton = toolButton("logcatFocusButton", st->standardIcon(QStyle::SP_TitleBarMaxButton), tr("Focus"),
                                  tr("Only the log: the controls hide (Esc or the button in the corner brings them back)"));

    controls_widget = new QWidget();
    auto *controls = new QHBoxLayout(controls_widget);
    controls->setContentsMargins(0, 0, 0, 0);
    controls->setSpacing(4);
    controls->addWidget(logcatEnable_checkbox);
    controls->addWidget(buffer_combobox);
    controls->addWidget(level_combobox);
    controls->addWidget(tag_lineedit);
    controls->addWidget(app_lineedit);
    controls->addSpacing(8);
    controls->addWidget(search_lineedit);
    controls->addWidget(searchPrevious_toolbutton);
    controls->addWidget(searchNext_toolbutton);
    controls->addSpacing(8);
    controls->addWidget(pause_toolbutton);
    controls->addWidget(clearView_toolbutton);
    controls->addWidget(clearDevice_toolbutton);
    controls->addWidget(save_toolbutton);
    controls->addStretch(1);
    controls->addWidget(showFilterSection_checkbox);
    controls->addWidget(focus_toolbutton);

    //results of logcat
    logcatAllResultADB_plaintextedit = new QPlainTextEdit();
    logcatAllResultADB_plaintextedit->setObjectName("logcatAllText");
    logcatAllResultADB_plaintextedit->setReadOnly(true);
    logcatAllResultADB_plaintextedit->setLineWrapMode(QPlainTextEdit::NoWrap);
    logcatAllResultADB_plaintextedit->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    highlighter = new LogcatHighlighter(logcatAllResultADB_plaintextedit->document());
    followEnd(logcatAllResultADB_plaintextedit);
    unfocus_toolbutton = toolButton("logcatUnfocusButton", st->standardIcon(QStyle::SP_TitleBarNormalButton), QString(),
                                    tr("Show the controls again (Esc)"));
    unfocus_toolbutton->setParent(logcatAllResultADB_plaintextedit);
    unfocus_toolbutton->setAutoRaise(false);
    unfocus_toolbutton->hide();
    logcatAllResultADB_plaintextedit->installEventFilter(this);

    //results of filtered logcat
    logcatFiltered_plaintextedit = new QPlainTextEdit();
    logcatFiltered_plaintextedit->setObjectName("logcatFilteredText");
    logcatFiltered_plaintextedit->setReadOnly(true);
    followEnd(logcatFiltered_plaintextedit);
    //chekcbox to enable filtering
    enableFilter_checkbox = new QCheckBox();
    enableFilter_checkbox->setObjectName("logcatFilterEnableCheck");
    enableFilter_checkbox->setToolTip(tr("Start match monitoring"));
    enableFilter_checkbox->setText(tr("Enable"));
    //combobox with filters (regexp or simple)
    filterCondition_combobox = new QComboBox();
    filterCondition_combobox->setObjectName("logcatFilterCombo");
    filterCondition_combobox->setEditable(true);
    filterCondition_combobox->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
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
    QDir().mkpath(filters_list_filepath) ;
    if (!QFileInfo::exists(filters_list_filepath + "/filters_list"))
        {
            QFile::copy(":/filters_list", filters_list_filepath + "/filters_list");
            QFile(filters_list_filepath + "/filters_list").setPermissions(QFile::WriteUser | QFile::WriteOwner | QFile::WriteGroup | QFile::ReadUser | QFile::ReadOwner | QFile::ReadGroup);
        }
    QString filtersList = ReadFullFile("filters_list");
    for (const QString &line : filtersList.split(QLatin1Char('\n')))
        {
            QString text;
            bool regexp = false;
            if (Logcat::parseSavedFilter(line, text, regexp))
                {
                    filterCondition_combobox->addItem(text, QVariant(regexp));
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

    filterSection_widget = new QWidget();
    auto *filterSection = new QVBoxLayout(filterSection_widget);
    filterSection->setContentsMargins(0, 0, 0, 0);
    auto *filterRow = new QHBoxLayout();
    filterRow->addWidget(enableFilter_checkbox);
    filterRow->addWidget(filterCondition_combobox, 1);
    filterRow->addWidget(rememberFilter_toolbutton);
    filterRow->addWidget(deleteFilter_toolbutton);
    filterRow->addWidget(useRegexp_checkbox);
    filterSection->addLayout(filterRow);
    filterSection->addWidget(logcatFiltered_plaintextedit, 1);

    //the log and the filter section share the height: drag the line between them, or collapse one
    panes_splitter = new QSplitter(Qt::Vertical);
    panes_splitter->setObjectName("logcatSplitter");
    panes_splitter->addWidget(logcatAllResultADB_plaintextedit);
    panes_splitter->addWidget(filterSection_widget);
    panes_splitter->setStretchFactor(0, 3);
    panes_splitter->setStretchFactor(1, 1);
    panes_splitter->setChildrenCollapsible(true);

    auto *logcat_layout = new QVBoxLayout();
    logcat_layout->setContentsMargins(4, 4, 4, 4);
    logcat_layout->addWidget(controls_widget);
    logcat_layout->addWidget(panes_splitter, 1);
    setLayout(logcat_layout);

    applySettings();

    //logcat
    proc = new QProcess(this);

    //on logcat stopped and started
    connect(proc, &QProcess::finished, this, &LogcatView::on_proc_closed);
    connect(proc, &QProcess::started, this, &LogcatView::on_proc_started);

    //on logcat received text
    connect(proc, &QProcess::readyRead, this, &LogcatView::updateText);

    //enable logcat
    connect(logcatEnable_checkbox, &QCheckBox::clicked, this, &LogcatView::on_logcatEnable_checkbox_clicked);
    connect(buffer_combobox, &QComboBox::currentIndexChanged, this, &LogcatView::restartLogcat);
    //the view's filter
    connect(level_combobox, &QComboBox::currentIndexChanged, this, &LogcatView::updateViewFilter);
    tagTimer.setSingleShot(true);
    tagTimer.setInterval(300);
    connect(tag_lineedit, &QLineEdit::textChanged, &tagTimer, qOverload<>(&QTimer::start));
    connect(&tagTimer, &QTimer::timeout, this, &LogcatView::updateViewFilter);
    connect(app_lineedit, &QLineEdit::returnPressed, this, &LogcatView::resolveApp);
    connect(app_lineedit, &QLineEdit::textChanged, this, [this](const QString &text)
    {
        if (text.trimmed().isEmpty())
            {
                resolveApp();
            }
    });
    appTimer.setInterval(5000);
    connect(&appTimer, &QTimer::timeout, this, &LogcatView::resolveApp);
    //search: marked as it is typed, Enter goes to the next
    searchTimer.setSingleShot(true);
    searchTimer.setInterval(250);
    connect(search_lineedit, &QLineEdit::textChanged, &searchTimer, qOverload<>(&QTimer::start));
    connect(&searchTimer, &QTimer::timeout, this, [this]() { highlighter->setSearch(search_lineedit->text()); });
    connect(search_lineedit, &QLineEdit::returnPressed, this, [this]()
    {
        find(QGuiApplication::keyboardModifiers() & Qt::ShiftModifier);
    });
    connect(searchNext_toolbutton, &QToolButton::clicked, this, [this]() { find(false); });
    connect(searchPrevious_toolbutton, &QToolButton::clicked, this, [this]() { find(true); });
    auto *searchShortcut = new QShortcut(QKeySequence::Find, this, nullptr, nullptr, Qt::WidgetWithChildrenShortcut);
    connect(searchShortcut, &QShortcut::activated, this, [this]()
    {
        setFocusMode(false);
        search_lineedit->setFocus();
        search_lineedit->selectAll();
    });
    auto *escapeShortcut = new QShortcut(QKeySequence(Qt::Key_Escape), this, nullptr, nullptr, Qt::WidgetWithChildrenShortcut);
    connect(escapeShortcut, &QShortcut::activated, this, [this]() { setFocusMode(false); });
    //pause, clear, save
    connect(pause_toolbutton, &QToolButton::toggled, this, [this](bool paused)
    {
        pause_toolbutton->setIcon(style()->standardIcon(paused ? QStyle::SP_MediaPlay : QStyle::SP_MediaPause));
        if (paused)
            {
                linesWhilePaused = 0;
                filterChangedWhilePaused = false;
            }
        else if (filterChangedWhilePaused || linesWhilePaused >= lines.size())
            {
                redraw();
            }
        else
            {
                //only what came meanwhile
                showLines(lines.mid(lines.size() - linesWhilePaused));
            }
    });
    connect(clearView_toolbutton, &QToolButton::clicked, this, [this]()
    {
        lines.clear();
        logcatAllResultADB_plaintextedit->clear();
        logcatFiltered_plaintextedit->clear();
    });
    connect(clearDevice_toolbutton, &QToolButton::clicked, this, [this]()
    {
        if (serial.isEmpty())
            {
                return;
            }
        //in the shell for the exit code: a timeout or an offline device must not read as cleared
        adb->executeAsync("-s " + serial + " shell " + ProcessActions::withExitCode("logcat -c"), this, [this](const QString &output)
        {
            const ProcessActions::Outcome outcome = ProcessActions::interpret(output);
            if (outcome.ok)
                {
                    notify::showSavedToast(this, tr("The device's log is cleared"));
                    return;
                }
            notify::showSavedToast(this, tr("The device's log is not cleared: %1")
                                   .arg(outcome.message.isEmpty() ? tr("no answer from the device") : outcome.message.right(300)), QString(), 5000);
        });
        lines.clear();
        logcatAllResultADB_plaintextedit->clear();
    });
    connect(save_toolbutton, &QToolButton::clicked, this, &LogcatView::saveView);
    connect(focus_toolbutton, &QToolButton::clicked, this, [this]() { setFocusMode(true); });
    connect(unfocus_toolbutton, &QToolButton::clicked, this, [this]() { setFocusMode(false); });
    //show hide filter section
    connect(showFilterSection_checkbox, &QCheckBox::clicked, this, &LogcatView::on_showFilterSection_checkbox_clicked);
    //on save filter action
    connect(rememberFilter_toolbutton, &QToolButton::clicked, this, &LogcatView::on_rememberFilter_toolbutton_clicked);
    //catch enter and connect it on save filter action
    connect(filterCondition_combobox->lineEdit(), &QLineEdit::returnPressed, this, &LogcatView::on_rememberFilter_toolbutton_clicked);
    //on delete filter action
    connect(deleteFilter_toolbutton, &QToolButton::clicked, this, &LogcatView::on_deleteFilter_toolbutton_clicked);
    //filter changed
    connect(filterCondition_combobox, &QComboBox::currentIndexChanged, this, &LogcatView::on_filterCondition_combobox_currentIndexChanged);
}

/*everything should be killed hope I didn't miss something*/
LogcatView::~LogcatView()
{
    //nobody is listening anymore: the process is stopped here, not left to be killed with this object
    proc->disconnect(this);
    proc->kill();
    proc->waitForFinished(2000);
}

bool LogcatView::isPaused() const
{
    return pause_toolbutton->isChecked();
}

void LogcatView::applySettings()
{
    lineLimit = maxLines();
    const int limit = lineLimit;
    logcatAllResultADB_plaintextedit->setMaximumBlockCount(limit);
    logcatFiltered_plaintextedit->setMaximumBlockCount(limit);
    if (lines.size() > limit)
        {
            lines.erase(lines.begin(), lines.begin() + (lines.size() - limit));
        }
}

/* device changed (adbViewer device list)
 * close logcat process
 * and restart logcat process if checkbox activted
 */
void LogcatView::deviceChanged(const QString &newSerial)
{
    serial = newSerial;
    restartLogcat();
    //the app's processes on the other device were others: found again from none
    viewFilter.package.clear();
    resolveApp();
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

/* logcat closed and, when enabled, started again (another device, another buffer):
 * its closing does not untick Enable then
 */
void LogcatView::restartLogcat()
{
    restarting = true;
    if (proc->state() != QProcess::NotRunning)
        {
            proc->close();
            proc->waitForFinished(2000);
        }
    restarting = false;
    if (logcatEnable_checkbox->isChecked())
        {
            startlogcat();
        }
}

/* Slot on logcat process closed */
void LogcatView::on_proc_closed(int reason)
{
    qCDebug(lcUi).noquote() << reason;
    if (proc->isOpen())
        {
            proc->close();
        }
    logcatFiltered_plaintextedit->appendPlainText("####### Adb closed " + QString::number(reason) + " #######");
    addLines({"####### Adb closed " + QString::number(reason) + " #######"});
    //closed to start again at once: the box stays as the user left it
    if (!restarting)
        {
            logcatEnable_checkbox->setChecked(false);
        }
}

/* Slot on logcat started */
void LogcatView::on_proc_started()
{
    if (serial != "")
        {
            logcatFiltered_plaintextedit->appendPlainText("####### New connection established to: " + serial + " #######");
            addLines({"####### New connection established to: " + serial + " #######"});
        }
}

/* simply function to start logcat
 * threadtime (the default of newer Androids, asked for on older ones too): time, pid, tid, level, tag
 */
void LogcatView::startlogcat()
{
    if (proc->processId() == 0)
        {
            QStringList arguments{"-s", serial, "logcat", "-v", "threadtime"};
            const QString buffer = buffer_combobox->currentData().toString();
            if (!buffer.isEmpty())
                {
                    arguments << "-b" << buffer;
                }
            qCInfo(lcAdb).noquote() << "adb" << arguments.join(' ');
            proc->start(adb->binary(), arguments);
        }
}

/* function to capture logcat output and handle filters
 * the lines into the buffer (and the view), the filter section's matches below
 */
void LogcatView::updateText()
{
    QList<QByteArray> rawLines;
    while (proc->canReadLine())
        {
            rawLines.append(proc->readLine());
        }
    parsers::LogcatChunk chunk = parsers::filterLogcatLines(rawLines, enableFilter_checkbox->isChecked(), useRegexp_checkbox->isChecked(), filterCondition_combobox->currentText());

    addLines(chunk.lines);
    if (chunk.simpleMatchesHtml != "")
        {
            logcatFiltered_plaintextedit->appendHtml(chunk.simpleMatchesHtml);
        }
    appendHtmlLines(logcatFiltered_plaintextedit, chunk.regexpMatchesHtml);
}

void LogcatView::addLines(const QStringList &newLines)
{
    if (newLines.isEmpty())
        {
            return;
        }
    //each line in its fields once, for the app followed and the view's filter
    QList<Logcat::Entry> entries;
    if (!viewFilter.package.isEmpty() || (!viewFilter.isEmpty() && !isPaused()))
        {
            entries.reserve(newLines.size());
            for (const QString &line : newLines)
                {
                    entries.append(Logcat::parse(line));
                }
        }
    if (!viewFilter.package.isEmpty())
        {
            followApp(entries);
        }
    lines += newLines;
    if (lines.size() > lineLimit)
        {
            lines.erase(lines.begin(), lines.begin() + (lines.size() - lineLimit));
        }
    if (isPaused())
        {
            linesWhilePaused += int(newLines.size());
            return;
        }
    showLines(newLines, entries);
}

void LogcatView::showLines(const QStringList &newLines, const QList<Logcat::Entry> &entries)
{
    QStringList shown;
    for (qsizetype i = 0; i < newLines.size(); i++)
        {
            const QString &line = newLines.at(i);
            if (viewFilter.isEmpty() || viewFilter.matches(i < entries.size() ? entries.at(i) : Logcat::parse(line)))
                {
                    shown << line;
                }
        }
    if (!shown.isEmpty())
        {
            //one append for the whole chunk; the view stays where it is when scrolled up
            logcatAllResultADB_plaintextedit->appendPlainText(shown.join('\n'));
        }
}

void LogcatView::redraw()
{
    drawnFilter = viewFilter;
    QStringList shown;
    for (const QString &line : std::as_const(lines))
        {
            if (viewFilter.isEmpty() || viewFilter.matches(Logcat::parse(line)))
                {
                    shown << line;
                }
        }
    logcatAllResultADB_plaintextedit->setPlainText(shown.join('\n'));
    logcatAllResultADB_plaintextedit->verticalScrollBar()->setValue(logcatAllResultADB_plaintextedit->verticalScrollBar()->maximum());
}

void LogcatView::updateViewFilter()
{
    viewFilter.minLevel = level_combobox->currentData().toString().at(0);
    viewFilter.tags = Logcat::Filter::splitTags(tag_lineedit->text());
    if (isPaused())
        {
            filterChangedWhilePaused = true;
        }
    else if (viewFilter != drawnFilter)
        {
            redraw();
        }
}

/* the app's processes (pidof, ps on old Androids), again every few seconds while asked for:
 * an app started again has another pid. The earlier ones stay (what the app wrote before a crash is
 * still shown); the system's "Start proc" lines add a new one at once (followApp)
 */
void LogcatView::resolveApp()
{
    const QString app = app_lineedit->text().trimmed();
    if (app.isEmpty())
        {
            appTimer.stop();
            if (!viewFilter.pids.isEmpty() || !viewFilter.package.isEmpty())
                {
                    viewFilter.pids.clear();
                    viewFilter.package.clear();
                    appRunning.clear();
                    app_lineedit->setToolTip(tr("Only this app (its package name) or these PIDs; Enter"));
                    updateViewFilter();
                }
            return;
        }
    appTimer.start();
    //numbers: these PIDs
    static const QRegularExpression pidList("^\\d+([ ,]+\\d+)*$");
    if (pidList.match(app).hasMatch())
        {
            QSet<int> pids;
            static const QRegularExpression separators("[ ,]+");
            for (const QString &pid : app.split(separators, Qt::SkipEmptyParts))
                {
                    pids.insert(pid.toInt());
                }
            if (pids != viewFilter.pids || !viewFilter.package.isEmpty())
                {
                    viewFilter.pids = pids;
                    viewFilter.package.clear();
                    updateViewFilter();
                }
            appTimer.stop();
            return;
        }
    //another app: its processes only
    if (viewFilter.package != app)
        {
            viewFilter.package = app;
            //nothing of it shown rather than everything until its processes are known
            viewFilter.pids = {kNotRunning};
            appRunning.clear();
            updateViewFilter();
        }
    if (serial.isEmpty())
        {
            return;
        }
    adb->executeAsync("-s " + serial + " shell pidof " + Shell::quote(app) + " || ps", this, [this, app](const QString &output)
    {
        if (app_lineedit->text().trimmed() != app || viewFilter.package != app)
            {
                return;
            }
        appRunning = Logcat::parsePids(output, app);
        QSet<int> pids = viewFilter.pids;
        for (int pid : std::as_const(appRunning))
            {
                pids.insert(pid);
            }
        if (pids.size() > 1)
            {
                pids.remove(kNotRunning);
            }
        updateAppToolTip();
        if (pids != viewFilter.pids)
            {
                viewFilter.pids = pids;
                updateViewFilter();
            }
    });
}

/* the system's lines about the app followed: a process of it started (shown from its first line on,
 * the view not drawn again), crashed or not responding (said in a toast)
 */
void LogcatView::followApp(const QList<Logcat::Entry> &entries)
{
    for (const Logcat::Entry &entry : entries)
        {
            const Logcat::AppEvent event = Logcat::appEvent(entry, viewFilter.package);
            switch (event.kind)
                {
                case Logcat::AppEvent::Kind::Started:
                    appRunning.insert(event.pid);
                    if (!viewFilter.pids.contains(event.pid))
                        {
                            //lines already drawn stay as they are: the filter changes the same for both
                            const bool drawn = drawnFilter == viewFilter;
                            viewFilter.pids.remove(kNotRunning);
                            viewFilter.pids.insert(event.pid);
                            if (drawn)
                                {
                                    drawnFilter = viewFilter;
                                }
                        }
                    updateAppToolTip();
                    break;
                case Logcat::AppEvent::Kind::Died:
                    appRunning.remove(event.pid);
                    updateAppToolTip();
                    break;
                case Logcat::AppEvent::Kind::Crashed:
                    appRunning.remove(event.pid);
                    updateAppToolTip();
                    notify::showSavedToast(this, tr("%1 crashed (PID %2)").arg(viewFilter.package).arg(event.pid), QString(), 4000);
                    break;
                case Logcat::AppEvent::Kind::NotResponding:
                    notify::showSavedToast(this, tr("%1 is not responding").arg(viewFilter.package), QString(), 4000);
                    break;
                case Logcat::AppEvent::Kind::None:
                    break;
                }
        }
}

void LogcatView::updateAppToolTip()
{
    QList<int> running(appRunning.begin(), appRunning.end());
    std::sort(running.begin(), running.end());
    QStringList list;
    for (int pid : running)
        {
            list << QString::number(pid);
        }
    const QString app = viewFilter.package;
    app_lineedit->setToolTip(list.isEmpty() ? tr("%1 is not running; its lines are shown once it starts").arg(app)
                                            : tr("%1: PID %2; followed when it starts again").arg(app, list.join(", ")));
}

void LogcatView::find(bool backwards)
{
    const QString text = search_lineedit->text();
    if (text.isEmpty())
        {
            return;
        }
    highlighter->setSearch(text);
    QPlainTextEdit *view = logcatAllResultADB_plaintextedit;
    const QTextDocument::FindFlags flags = backwards ? QTextDocument::FindBackward : QTextDocument::FindFlags();
    bool found = view->find(text, flags);
    if (!found)
        {
            //from the other end
            QTextCursor cursor = view->textCursor();
            cursor.movePosition(backwards ? QTextCursor::End : QTextCursor::Start);
            view->setTextCursor(cursor);
            found = view->find(text, flags);
        }
    search_lineedit->setStyleSheet(found ? QString() : QString("QLineEdit { background: #ffd0d0; }"));
}

void LogcatView::saveView()
{
    const QString folder = AppPaths::sessionDir(sessionFolder);
    QDir().mkpath(folder);
    const QString path = folder + "logcat_" + QDateTime::currentDateTime().toString("yyyy-MM-dd_hh.mm.ss") + ".txt";
    QString error;
    if (!TextFile::save(path, (logcatAllResultADB_plaintextedit->toPlainText() + "\n").toUtf8(), &error, QIODevice::Text))
        {
            notify::showSavedToast(this, tr("Not saved: %1").arg(error));
            return;
        }
    notify::showSavedToast(this, tr("Saved the log \u2192 %1").arg(QDir::toNativeSeparators(path)), path);
}

void LogcatView::setFocusMode(bool focus)
{
    controls_widget->setVisible(!focus);
    filterSection_widget->setVisible(!focus && !showFilterSection_checkbox->isChecked());
    unfocus_toolbutton->setVisible(focus);
    if (focus)
        {
            placeUnfocusButton();
            unfocus_toolbutton->raise();
            logcatAllResultADB_plaintextedit->setFocus();
        }
}

void LogcatView::placeUnfocusButton()
{
    QPlainTextEdit *view = logcatAllResultADB_plaintextedit;
    const int scrollbar = view->verticalScrollBar()->isVisible() ? view->verticalScrollBar()->width() : 0;
    unfocus_toolbutton->adjustSize();
    unfocus_toolbutton->move(view->width() - unfocus_toolbutton->width() - scrollbar - 4, 4);
}

bool LogcatView::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == logcatAllResultADB_plaintextedit && event->type() == QEvent::Resize && unfocus_toolbutton->isVisible())
        {
            placeUnfocusButton();
        }
    return QGroupBox::eventFilter(watched, event);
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
            qCDebug(lcUi).noquote() << "selection comboBox_env: " + QString::number(index);
            if (index != -1)     // -1 for not found
                {

                    filterCondition_combobox->setCurrentIndex(index);
                    useRegexp_checkbox->setChecked(filterCondition_combobox->currentData().toBool());
                }
            else
                {
                    qCDebug(lcUi).noquote() << "index not found!!!";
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
    qCDebug(lcUi).noquote() << "selection comboBox_env: " + QString::number(index);
    if (index != -1)     // -1 for not found
        {

            filterCondition_combobox->removeItem(index);
        }
    else
        {
            qCDebug(lcUi).noquote() << "index not found!!!";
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
    qCDebug(lcUi).noquote() << saveItems;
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

/* Hide show filter section (the filter row and its matches, below the log) */
void LogcatView::on_showFilterSection_checkbox_clicked()
{
    const bool hide = showFilterSection_checkbox->isChecked();
    filterSection_widget->setVisible(!hide && controls_widget->isVisible());
    showFilterSection_checkbox->setText(hide ? tr("Show filter section") : tr("Hide filter section"));
}
