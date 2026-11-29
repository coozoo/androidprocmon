/* Author: Yuriy Kuzin
 */
#include "consoletab.h"
#include "shellquote.h"

#include <QAbstractItemView>
#include <QApplication>
#include <QClipboard>
#include <QFontDatabase>
#include <QGridLayout>
#include <QKeyEvent>
#include <QStringListModel>
#include <QStyle>
#include <QTextCursor>

namespace {
const QColor kOutput(0, 220, 0);
const QColor kPrompt(255, 210, 60);
const QColor kNotice(120, 170, 255);
const QColor kError(255, 90, 90);
}

ConsoleTab::ConsoleTab(AdbClient *adbClient, QCompleter *completer, QWidget *parent) : QWidget(parent), adb(adbClient), history(completer)
{
    session = new ConsoleSession(adbClient, this);

    //plaintextedit to show it like command line style
    output_plaintextedit = new QPlainTextEditCursor();
    output_plaintextedit->setObjectName("consoleOutput");
    output_plaintextedit->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    QPalette palette = output_plaintextedit->palette();
    palette.setColor(QPalette::Base, Qt::black);
    palette.setColor(QPalette::Text, kOutput);
    output_plaintextedit->setPalette(palette);
    output_plaintextedit->setReadOnly(true);
    output_plaintextedit->setMaximumBlockCount(20000);
    output_plaintextedit->setTextInteractionFlags(output_plaintextedit->textInteractionFlags() | Qt::TextSelectableByKeyboard);

    input_lineedit = new QLineEdit();
    input_lineedit->setObjectName("consoleInput");
    input_lineedit->setCompleter(history);
    input_lineedit->setPlaceholderText(tr("Command (Up/Down: history, Ctrl+R: search it, Tab: paths, Ctrl+C: stop, Ctrl+L: clear)"));
    input_lineedit->installEventFilter(this);
    execute_pushbutton = new QPushButton(tr("Execute"));
    execute_pushbutton->setObjectName("consoleExecuteButton");
    execute_pushbutton->setToolTip(tr("Execute on device"));
    stop_toolbutton = new QToolButton();
    stop_toolbutton->setObjectName("consoleResetButton");
    stop_toolbutton->setIcon(style()->standardIcon(QStyle::SP_BrowserStop));
    stop_toolbutton->setToolTip(tr("Stop the running command (Ctrl+C): the shell starts again in the same folder"));

    auto *layout = new QGridLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(output_plaintextedit, 0, 0, 1, 3);
    layout->addWidget(input_lineedit, 1, 0);
    layout->addWidget(execute_pushbutton, 1, 1);
    layout->addWidget(stop_toolbutton, 1, 2);

    connect(execute_pushbutton, &QPushButton::clicked, this, &ConsoleTab::execute);
    connect(input_lineedit, &QLineEdit::returnPressed, this, &ConsoleTab::execute);
    connect(stop_toolbutton, &QToolButton::clicked, this, [this]()
    {
        loopTimer.stop();
        waiting.clear();
        if (session->isBusy())
            {
                session->interrupt();
                appendText(lineStart() + tr("^C (the shell started again in %1)").arg(session->cwd()) + "\n", kNotice);
            }
    });
    //typing over the output goes to the command line
    connect(output_plaintextedit, &QPlainTextEditCursor::keyPressed, this, [this](QKeyEvent *e)
    {
        if (!e->text().isEmpty() && e->text().at(0).isPrint())
            {
                input_lineedit->setFocus();
                input_lineedit->insert(e->text());
            }
    });
    connect(session, &ConsoleSession::output, this, [this](const QString &text) { appendText(text, kOutput); });
    connect(session, &ConsoleSession::finished, this, [this](int exitCode, const QString &)
    {
        if (exitCode != 0)
            {
                appendText(lineStart() + tr("(exit code %1)").arg(exitCode) + "\n", kNotice);
            }
        if (!waiting.isEmpty())
            {
                startCommand(waiting.takeFirst());
            }
        else if (loopSeconds > 0 && !lastCommand.isEmpty())
            {
                loopTimer.start(loopSeconds * 1000);
            }
    });
    connect(session, &ConsoleSession::ended, this, [this](const QString &why)
    {
        loopTimer.stop();
        waiting.clear();
        appendText(lineStart() + "####### Adb closed: " + why + " ####### device: " + session->serial() + "\n", kNotice);
    });
    connect(session, &ConsoleSession::rootFailed, this, [this](const QString &why)
    {
        appendText(lineStart() + why + "\n", kError);
        emit rootFailed(why);
    });
    loopTimer.setSingleShot(true);
    connect(&loopTimer, &QTimer::timeout, this, [this]()
    {
        if (loopSeconds > 0 && !lastCommand.isEmpty() && !session->isBusy())
            {
                prompt(lastCommand);
                session->run(lastCommand);
            }
    });
}

void ConsoleTab::setLoop(int seconds)
{
    loopSeconds = seconds;
    if (seconds <= 0)
        {
            loopTimer.stop();
        }
}

void ConsoleTab::setRoot(bool root)
{
    if (root != session->isRoot())
        {
            appendText(lineStart() + (root ? tr("####### Trying to get root privileges #######") : tr("####### Root left #######")) + "\n", kNotice);
            session->setRoot(root);
        }
}

void ConsoleTab::setSerial(const QString &serial)
{
    loopTimer.stop();
    session->setSerial(serial);
}

void ConsoleTab::insertCommand(const QString &command)
{
    input_lineedit->setText(command);
    input_lineedit->setFocus();
    input_lineedit->end(false);
}

void ConsoleTab::clearOutput()
{
    output_plaintextedit->clear();
}

bool ConsoleTab::find(const QString &text, bool backwards)
{
    if (text.isEmpty())
        {
            return true;
        }
    const QTextDocument::FindFlags flags = backwards ? QTextDocument::FindBackward : QTextDocument::FindFlags();
    if (output_plaintextedit->find(text, flags))
        {
            return true;
        }
    QTextCursor cursor = output_plaintextedit->textCursor();
    cursor.movePosition(backwards ? QTextCursor::End : QTextCursor::Start);
    output_plaintextedit->setTextCursor(cursor);
    return output_plaintextedit->find(text, flags);
}

void ConsoleTab::appendText(const QString &text, const QColor &color)
{
    QTextCursor cursor(output_plaintextedit->document());
    cursor.movePosition(QTextCursor::End);
    QTextCharFormat format;
    format.setForeground(color);
    cursor.insertText(text, format);
    output_plaintextedit->setTextCursor(cursor);
    output_plaintextedit->ensureCursorVisible();
}

/* a line break first when the output so far does not end with one (a notice, a prompt on a line of its own) */
QString ConsoleTab::lineStart() const
{
    const QString all = output_plaintextedit->toPlainText();
    return all.isEmpty() || all.endsWith('\n') ? QString() : QString("\n");
}

/* "serial:/sdcard $ command" on a line of its own */
void ConsoleTab::prompt(const QString &command)
{
    const QString newline = lineStart();
    const QString where = session->cwd().isEmpty() ? QString() : ":" + session->cwd();
    appendText(newline + session->serial() + where + (session->isRoot() ? " # " : " $ ") + command + "\n", kPrompt);
}

void ConsoleTab::execute()
{
    const QString command = input_lineedit->text().trimmed();
    historyIndex = -1;
    if (command.isEmpty())
        {
            return;
        }
    if (command == "clear")
        {
            clearOutput();
        }
    else if (session->isBusy())
        {
            waiting << command;
        }
    else
        {
            startCommand(command);
        }
    lastCommand = command;
    emit commandRun(command);
    input_lineedit->clear();
    input_lineedit->setFocus();
}

void ConsoleTab::startCommand(const QString &command)
{
    prompt(command);
    session->run(command);
}

/* Up (older) and Down (newer) through the history; the line being typed comes back at the end */
void ConsoleTab::showHistory(int step)
{
    const QAbstractItemModel *model = history->model();
    if (historyIndex == -1)
        {
            typed = input_lineedit->text();
        }
    const int next = qBound(-1, historyIndex + step, model->rowCount() - 1);
    if (next == historyIndex)
        {
            return;
        }
    historyIndex = next;
    input_lineedit->setText(historyIndex < 0 ? typed : model->index(historyIndex, 0).data().toString());
}

/* Tab: the path being typed completed from its folder on the device
 * (a shell of its own lists it: the console's may be running a command)
 */
void ConsoleTab::complete()
{
    if (session->serial().isEmpty())
        {
            return;
        }
    const QString text = input_lineedit->text();
    const int position = input_lineedit->cursorPosition();
    const QString line = text.left(position);
    const int space = int(line.lastIndexOf(' '));
    const QString word = line.mid(space + 1);
    const QString folder = ConsoleSession::folderToList(word, session->cwd());
    adb->executeAsync("-s " + session->serial() + " shell ls -1ap " + Shell::quote(folder), this,
                      [this, text, position, space, word](const QString &listing)
    {
        //typed on meanwhile: that wins
        if (input_lineedit->text() != text)
            {
                return;
            }
        const ConsoleSession::Completion completion = ConsoleSession::complete(word, listing);
        if (completion.word != word)
            {
                input_lineedit->setText(text.left(space + 1) + completion.word + text.mid(position));
                input_lineedit->setCursorPosition(position + int(completion.word.size() - word.size()));
            }
        if (!completion.candidates.isEmpty())
            {
                appendText(lineStart() + completion.candidates.join("  ") + "\n", kNotice);
            }
    });
}

bool ConsoleTab::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == input_lineedit && event->type() == QEvent::KeyPress)
        {
            auto *key = static_cast<QKeyEvent *>(event);
            const bool popup = history->popup() && history->popup()->isVisible();
            if (!popup && key->key() == Qt::Key_Up)
                {
                    showHistory(1);
                    return true;
                }
            if (!popup && key->key() == Qt::Key_Down)
                {
                    showHistory(-1);
                    return true;
                }
            if (key->key() == Qt::Key_Tab)
                {
                    complete();
                    return true;
                }
            if (key->modifiers() & Qt::ControlModifier)
                {
                    switch (key->key())
                        {
                        case Qt::Key_C:
                            //selected text is copied, otherwise the running command stops
                            if (input_lineedit->hasSelectedText())
                                {
                                    return false;
                                }
                            stop_toolbutton->click();
                            return true;
                        case Qt::Key_L:
                            clearOutput();
                            return true;
                        case Qt::Key_R:
                            //the history that contains what is typed
                            history->setFilterMode(Qt::MatchContains);
                            history->setCompletionPrefix(input_lineedit->text());
                            history->complete();
                            return true;
                        default:
                            break;
                        }
                }
        }
    return QWidget::eventFilter(watched, event);
}
