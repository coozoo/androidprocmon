/* Author: Yuriy Kuzin
 * Downloads Google's Android SDK Platform-Tools (adb) on the user's word, after its terms.
 */
#ifndef PLATFORMTOOLSDIALOG_H
#define PLATFORMTOOLSDIALOG_H

#include <QDialog>
#include <QNetworkAccessManager>
#include "platformtools.h"

class QCheckBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;

// adb cannot come with the program (see PlatformTools), so this gets it: asks Google which
// Platform-Tools is the latest, shows Google's terms, and once the user agreed downloads the
// zip, checks it, unpacks it into AppPaths::dataDir() and sets it as the adb to use.
// On Linux it first points to the distribution's package, which updates with the system.
class PlatformToolsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit PlatformToolsDialog(QWidget *parent = nullptr);

    // adb was never found: neither set, nor next to the program, nor in PATH
    static bool adbMissing();

signals:
    // the "adbPath" setting now names the adb downloaded
    void adbChanged(const QString &adb);

private:
    void askGoogle();
    void install();
    // unpacks zip, and puts its platform-tools in place of the old one; empty or why not
    QString unpack(const QString &zip);

    QNetworkAccessManager m_network;
    PlatformTools::Package m_package;
    QLabel *m_status = nullptr;
    QPlainTextEdit *m_terms = nullptr;
    QCheckBox *m_agree = nullptr;
    QPushButton *m_download = nullptr;
};

#endif // PLATFORMTOOLSDIALOG_H
