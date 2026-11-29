/* Author: Yuriy Kuzin
 * One adb command that keeps running (a loop on the device), its output as frames (each ended by a marker
 * line) or as whole lines; how it ended. The monitors' common part.
 */
#ifndef ADBSTREAM_H
#define ADBSTREAM_H

#include <QObject>
#include <QProcess>
#include <QStringList>

class AdbStream : public QObject
{
    Q_OBJECT
public:
    explicit AdbStream(QObject *parent = nullptr);
    ~AdbStream();

    enum class Channels { Merged, Separate };

    //marker: frames ended by this line; empty: whole lines. Merged: the device's complaints (stderr) in the output;
    //Separate: they only tell why it ended. Running already: it starts again (no stopped() for the old one)
    void start(const QString &program, const QStringList &arguments, const QString &marker, Channels channels = Channels::Merged);
    void stop();
    bool isRunning() const { return process->state() != QProcess::NotRunning; }
    //what came after the last whole frame or line
    QString pending() const { return buffer; }

signals:
    void frame(const QString &text);
    void lines(const QStringList &lines);
    //why: empty when stop() was asked; else the device's last words, or how adb ended
    void stopped(const QString &why);

private:
    void read();

    QProcess *process;
    QString marker;
    QString buffer;
    QString errors;
    bool stopping = false;
    bool restarting = false;
};

#endif // ADBSTREAM_H
