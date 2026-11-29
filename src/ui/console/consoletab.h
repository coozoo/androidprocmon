/* Author: Yuriy Kuzin
 * One console tab: the output like a terminal, the command line, its own shell on the device.
 */
#ifndef CONSOLETAB_H
#define CONSOLETAB_H

#include <QCompleter>
#include <QLineEdit>
#include <QPushButton>
#include <QTimer>
#include <QToolButton>
#include <QWidget>
#include "consolesession.h"
#include "qplaintexteditcursor.h"

class ConsoleTab : public QWidget
{
    Q_OBJECT
public:
    //completer - the history, shared by the tabs
    ConsoleTab(AdbClient *adbClient, QCompleter *completer, QWidget *parent = nullptr);

    ConsoleSession *session;
    QPlainTextEditCursor *output_plaintextedit;
    QLineEdit *input_lineedit;
    QPushButton *execute_pushbutton;
    QToolButton *stop_toolbutton;

    //the command again every `seconds` once it ended, until switched off (0)
    void setLoop(int seconds);
    void setRoot(bool root);
    void setSerial(const QString &serial);
    //the command line gets text (a snippet), the cursor at its end
    void insertCommand(const QString &command);
    void clearOutput();
    //output searched from the cursor; false when not found (also from the other end)
    bool find(const QString &text, bool backwards);

signals:
    //a command was run (for the history)
    void commandRun(const QString &command);
    void rootFailed(const QString &why);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void execute();
    void complete();
    void appendText(const QString &text, const QColor &color);
    void prompt(const QString &command);
    QString lineStart() const;
    void showHistory(int step);

    AdbClient *adb;
    QCompleter *history;
    //Up/Down through the history: -1 is the line being typed
    int historyIndex = -1;
    QString typed;
    QString lastCommand;
    //typed while one runs: each starts (with its prompt) when the one before has ended
    QStringList waiting;
    void startCommand(const QString &command);
    int loopSeconds = 0;
    QTimer loopTimer;
};

#endif // CONSOLETAB_H
