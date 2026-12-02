/* Author: Yuriy Kuzin
 */
#include "screencaptureview.h"

#include <QClipboard>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QImage>
#include <QStyle>
#include "adbclient.h"
#include "apppaths.h"
#include "savedtoast.h"

ScreenCaptureView::ScreenCaptureView(AdbClient *adbClient, QWidget *parent) : QWidget(parent), adb(adbClient)
{
    capture = new ScreenCapture(this);
    screenshot_toolbutton = new QToolButton();
    screenshot_toolbutton->setObjectName("screenshotButton");
    screenshot_toolbutton->setText(tr("Screenshot"));
    screenshot_toolbutton->setToolTip(tr("A screenshot of the device: saved into the data folder and copied to the clipboard"));
    record_toolbutton = new QToolButton();
    record_toolbutton->setObjectName("recordScreenButton");
    record_toolbutton->setIcon(style()->standardIcon(QStyle::SP_MediaPlay));
    record_toolbutton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(2);
    layout->addWidget(screenshot_toolbutton);
    layout->addWidget(record_toolbutton);

    connect(screenshot_toolbutton, &QToolButton::clicked, this, &ScreenCaptureView::screenshot);
    connect(record_toolbutton, &QToolButton::clicked, this, &ScreenCaptureView::toggleRecording);
    clock.setInterval(1000);
    connect(&clock, &QTimer::timeout, this, &ScreenCaptureView::updateButtons);
    connect(capture, &ScreenCapture::screenshotSaved, this, [this](const QString &path)
    {
        saved = path;
        const QImage image(path);
        if (!image.isNull())
            {
                QGuiApplication::clipboard()->setImage(image);
            }
        updateButtons();
        notify::showSavedToast(this, tr("Saved %1 (copied to the clipboard)").arg(QFileInfo(path).fileName()), path);
    });
    connect(capture, &ScreenCapture::recordingStarted, this, [this]()
    {
        clock.start();
        updateButtons();
    });
    connect(capture, &ScreenCapture::recordingSaved, this, [this](const QString &path)
    {
        saved = path;
        clock.stop();
        updateButtons();
        notify::showSavedToast(this, tr("Saved %1").arg(QFileInfo(path).fileName()), path);
    });
    connect(capture, &ScreenCapture::failed, this, [this](const QString &error)
    {
        clock.stop();
        updateButtons();
        notify::showSavedToast(this, tr("Nothing saved: %1").arg(error), QString(), 5000);
    });
    updateButtons();
}

void ScreenCaptureView::deviceChanged(const QString &newSerial, bool isUsable)
{
    serial = newSerial;
    usable = isUsable;
    updateButtons();
}

QString ScreenCaptureView::newFile(const QString &kind, const QString &suffix) const
{
    const QString folder = AppPaths::sessionDir(sessionFolder);
    QDir().mkpath(folder);
    const QString stamp = QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");
    QString path = folder + kind + "_" + stamp + "." + suffix;
    //two within a second
    for (int i = 2; QFileInfo::exists(path); ++i)
        {
            path = folder + kind + "_" + stamp + "_" + QString::number(i) + "." + suffix;
        }
    return path;
}

void ScreenCaptureView::screenshot()
{
    if (!usable || capture->isTakingScreenshot())
        {
            return;
        }
    capture->screenshot(adb->binary(), serial, newFile("screenshot", "png"));
    updateButtons();
}

void ScreenCaptureView::toggleRecording()
{
    if (capture->isRecording())
        {
            capture->stopRecording();
            record_toolbutton->setEnabled(false);
            record_toolbutton->setText(tr("Saving..."));
            return;
        }
    if (!usable)
        {
            return;
        }
    capture->startRecording(adb->binary(), serial, newFile("screenrecord", "mp4"));
    updateButtons();
}

void ScreenCaptureView::updateButtons()
{
    screenshot_toolbutton->setEnabled(usable && !capture->isTakingScreenshot());
    if (capture->isRecording())
        {
            const int seconds = capture->recordedSeconds();
            record_toolbutton->setEnabled(true);
            record_toolbutton->setIcon(style()->standardIcon(QStyle::SP_MediaStop));
            record_toolbutton->setText(tr("Stop %1:%2").arg(seconds / 60).arg(seconds % 60, 2, 10, QChar('0')));
            record_toolbutton->setToolTip(tr("Stop the recording and save it (it stops by itself after %1 minutes)")
                                              .arg(ScreenCapture::kMaxSeconds / 60));
            return;
        }
    record_toolbutton->setEnabled(usable);
    record_toolbutton->setIcon(style()->standardIcon(QStyle::SP_MediaPlay));
    record_toolbutton->setText(tr("Record"));
    record_toolbutton->setToolTip(tr("Record the device's screen into the data folder (up to %1 minutes)")
                                      .arg(ScreenCapture::kMaxSeconds / 60));
}
