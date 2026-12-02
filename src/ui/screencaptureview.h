/* Author: Yuriy Kuzin
 * Two buttons next to the device list: a screenshot of the device (saved into the data folder and copied
 * to the clipboard) and a recording of its screen (the button counts the time and stops it).
 */
#ifndef SCREENCAPTUREVIEW_H
#define SCREENCAPTUREVIEW_H

#include <QTimer>
#include <QToolButton>
#include <QWidget>
#include "screencapture.h"

class AdbClient;

class ScreenCaptureView : public QWidget
{
    Q_OBJECT
public:
    ScreenCaptureView(AdbClient *adbClient, QWidget *parent = nullptr);

    QToolButton *screenshot_toolbutton;
    QToolButton *record_toolbutton;
    ScreenCapture *capture;

    void setSessionFolder(const QString &folder) { sessionFolder = folder; }
    //the device chosen; the buttons only work with one that answers
    void deviceChanged(const QString &serial, bool usable);
    //where the last screenshot or recording went
    QString lastSaved() const { return saved; }

public slots:
    void screenshot();
    //starts a recording, or stops the one going on
    void toggleRecording();

private:
    //"screenshot_20261202_101500.png" in the data folder (made when missing)
    QString newFile(const QString &kind, const QString &suffix) const;
    void updateButtons();

    AdbClient *adb;
    QString serial;
    bool usable = false;
    QString sessionFolder;
    QString saved;
    QTimer clock;
};

#endif // SCREENCAPTUREVIEW_H
