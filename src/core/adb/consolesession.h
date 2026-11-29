/* Author: Yuriy Kuzin
 * The console's shell on the device: one adb shell kept open, a command at a time, its output,
 * when it ended (exit code) and where the shell is (its directory).
 */
#ifndef CONSOLESESSION_H
#define CONSOLESESSION_H

#include <QList>
#include <QObject>
#include <QProcess>
#include <QStringList>
#include "adbclient.h"

// adb shell without a terminal: what is written goes to the shell's input, so "cd" and variables
// stay. After each command the shell prints a marker line with the exit code and the directory
// (printf '\n__APM_DONE__ <code> <dir>\n'): taken out of the output, it says the command ended.
// Without a terminal Ctrl+C cannot reach the command: interrupt() starts the shell again, back in
// the same directory (and root again when asked for).
class ConsoleSession : public QObject
{
    Q_OBJECT
public:
    explicit ConsoleSession(AdbClient *adbClient, QObject *parent = nullptr);
    ~ConsoleSession();

    void setSerial(const QString &serial);
    QString serial() const { return deviceSerial; }
    //su once the shell starts (now, when it runs)
    void setRoot(bool root);
    bool isRoot() const { return root; }

    //command into the shell (started when it is not); queued behind a running one
    void run(const QString &command);
    //the running command stopped: the shell started again in the same directory
    void interrupt();
    void stop();

    //a command of the user's is running (not ours: cd back, su)
    bool isBusy() const;
    bool isOpen() const { return process->state() != QProcess::NotRunning; }
    QString cwd() const { return directory; }

    static QString marker() { return QStringLiteral("__APM_DONE__"); }

    // Tab: the path being typed completed from the listing of its folder ("ls -1ap <folder>")
    struct Completion
    {
        QString word;            // the word completed as far as all matches agree
        QStringList candidates;  // the matches when there is more than one
    };
    //the folder to list for word (the last word of the line), absolute; cwd - the shell's directory
    static QString folderToList(const QString &word, const QString &cwd);
    static Completion complete(const QString &word, const QString &listing);
    //terminal colour and cursor codes out of text
    static QString stripAnsi(const QString &text);

signals:
    //what the command printed (as it comes, markers and colour codes taken out)
    void output(const QString &text);
    //the command ended
    void finished(int exitCode, const QString &cwd);
    //the shell is gone without being stopped (the device went away): why
    void ended(const QString &why);
    //su asked for and not had: why ("su is not on this device")
    void rootFailed(const QString &why);

private:
    struct Pending
    {
        QString command;
        bool silent;     // ours (cd back, su): its output not shown
        bool rootCheck;  // su: its exit code says whether root was had
    };
    void start();
    void send(const QString &command, bool silent, bool rootCheck = false);
    void read();

    AdbClient *adb;
    QProcess *process;
    QString deviceSerial;
    bool root = false;
    bool stopping = false;
    QString directory;
    QString buffer;
    QList<Pending> queue;
};

#endif // CONSOLESESSION_H
