/* Author: Yuriy Kuzin
 * Connect a phone over Wi-Fi: pairing (Android 11+), or switching over from USB (any Android).
 */
#ifndef WIFIDIALOG_H
#define WIFIDIALOG_H

#include <QDialog>
#include <QPointer>

class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class adbViewer;

// What adb pair / connect / tcpip / disconnect answer is read by WifiDebug (core); the commands run
// without blocking, one at a time, each line of it in the log at the bottom. A device connected
// here is chosen in the device list once it shows up there.
class WifiDialog : public QDialog
{
    Q_OBJECT

public:
    explicit WifiDialog(adbViewer *viewer, QWidget *parent = nullptr);

private:
    void pair();
    void connectTo(const QString &address);
    void switchFromUsb();
    void disconnectDevice();
    //runs "adb <command>", logs it and its answer, then done(answer)
    void run(const QString &command, std::function<void(const QString &)> done, int timeoutMs = 20000);
    void log(const QString &line);
    void setBusy(bool busy);
    //the chosen device (for the USB way) and the network devices (for Disconnect), as listed now
    void updateDevices();

    QPointer<adbViewer> viewer;
    QLineEdit *pairAddress_lineedit;
    QLineEdit *pairCode_lineedit;
    QPushButton *pair_pushbutton;
    QLineEdit *connectAddress_lineedit;
    QPushButton *connect_pushbutton;
    QLabel *usbDevice_label;
    QPushButton *switch_pushbutton;
    QComboBox *networkDevices_combobox;
    QPushButton *disconnect_pushbutton;
    QPlainTextEdit *log_plaintextedit;
    bool busy = false;
};

#endif // WIFIDIALOG_H
