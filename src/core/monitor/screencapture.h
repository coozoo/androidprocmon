/* Author: Yuriy Kuzin
 * The device's screen on the computer: a screenshot (screencap, its PNG through adb exec-out) and a
 * recording (screenrecord into /data/local/tmp, stopped with Ctrl+C so the video is finished, then
 * copied to the computer and removed from the device).
 */
#ifndef SCREENCAPTURE_H
#define SCREENCAPTURE_H

#include <QElapsedTimer>
#include <QObject>
#include <QProcess>
#include <QString>
#include <QStringList>

class ScreenCapture : public QObject
{
    Q_OBJECT
public:
    //screenrecord's own limit
    static const int kMaxSeconds = 180;

    explicit ScreenCapture(QObject *parent = nullptr);
    //a recording or its copy going on is stopped and its file removed from the device (nobody waits for it),
    //a part copied or a screenshot half taken from the computer
    ~ScreenCapture();

    bool isTakingScreenshot() const { return shot->state() != QProcess::NotRunning; }
    bool isRecording() const { return recording; }
    //seconds since the recording started
    int recordedSeconds() const { return recording ? int(clock.elapsed() / 1000) : 0; }

    void screenshot(const QString &adbBinary, const QString &serial, const QString &localPath);
    void startRecording(const QString &adbBinary, const QString &serial, const QString &localPath,
                        int seconds = kMaxSeconds);
    //the video is finished on the device, then copied (recordingSaved or failed)
    void stopRecording();

    static QStringList screenshotArguments(const QString &serial);
    //where the device keeps the video until it is copied
    static QString remotePath(qint64 stamp);
    static QString recordCommand(const QString &remote, int seconds);
    //Ctrl+C to this recording only (the device may have another screenrecord of its own)
    static QString stopCommand(const QString &remote);
    static QString removeCommand(const QString &remote);
    //screencap's output is a PNG (an error of the device's is text)
    static bool isPng(const QByteArray &head);

signals:
    void screenshotSaved(const QString &localPath);
    void recordingStarted();
    void recordingSaved(const QString &localPath);
    //what went wrong (the device's or adb's words)
    void failed(const QString &error);

private:
    void recordFinished();
    void pulled(int exitCode);
    void adbShell(const QString &command);
    static void stopProcess(QProcess *process);

    QProcess *shot;
    QProcess *record;
    QProcess *pull;
    QString binary, serialNow, remote, local;
    //the screenshot's file (one can be taken while a recording goes on)
    QString shotLocal;
    bool recording = false;
    QElapsedTimer clock;
};

#endif // SCREENCAPTURE_H
