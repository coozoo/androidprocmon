/* Author: Yuriy Kuzin
 */
#include "platformtoolsdialog.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QMessageBox>
#include <QNetworkReply>
#include <QPlainTextEdit>
#include <QProcess>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QVBoxLayout>
#include "adbclient.h"
#include "apppaths.h"
#include "download.h"
#include "ziparchive.h"

PlatformToolsDialog::PlatformToolsDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle(tr("Android platform-tools"));
    setWindowIcon(QIcon(":/images/configuration.png"));
    resize(640, 560);
    auto *layout = new QVBoxLayout(this);

    const QString adb = AdbClient::locate();
    auto *intro = new QLabel(this);
    intro->setWordWrap(true);
    intro->setTextFormat(Qt::RichText);
    intro->setOpenExternalLinks(true);
    intro->setText(tr("androidprocmon talks to the phone through adb, which is part of Google's "
                      "<a href=\"%1\">Android SDK Platform-Tools</a>. Google's terms do not allow passing adb on "
                      "together with another program, so it is not included; it can be downloaded from Google "
                      "here instead.").arg(PlatformTools::pageUrl().toString())
                   + "<br><br>"
                   + (adbMissing() ? tr("No adb is found now.")
                      : tr("adb used now: %1").arg((adb.isEmpty() ? QStringLiteral("adb") : adb).toHtmlEscaped())));
    layout->addWidget(intro);

#ifdef Q_OS_LINUX
    auto *distro = new QLabel(this);
    distro->setWordWrap(true);
    distro->setTextFormat(Qt::RichText);
    distro->setTextInteractionFlags(Qt::TextSelectableByMouse);
    distro->setText(tr("Your distribution has adb too, and updates it with the rest of the system:")
                    + "<br><code>sudo apt install adb</code> (Debian, Ubuntu)"
                    + "<br><code>sudo dnf install android-tools</code> (Fedora)"
                    + "<br><code>sudo pacman -S android-tools</code> (Arch)");
    layout->addWidget(distro);
#endif

    m_status = new QLabel(tr("Asking Google which version is the latest..."), this);
    m_status->setWordWrap(true);
    m_status->setTextFormat(Qt::RichText);
    m_status->setOpenExternalLinks(true);
    layout->addWidget(m_status);

    m_terms = new QPlainTextEdit(this);
    m_terms->setObjectName("platformToolsTerms_plainTextEdit");
    m_terms->setReadOnly(true);
    m_terms->hide();
    layout->addWidget(m_terms, 1);
    m_agree = new QCheckBox(tr("I have read Google's terms above and agree to them"), this);
    m_agree->setObjectName("platformToolsAgree_checkBox");
    m_agree->setEnabled(false);
    layout->addWidget(m_agree);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    m_download = buttons->addButton(tr("Download"), QDialogButtonBox::AcceptRole);
    m_download->setObjectName("platformToolsDownload_pushButton");
    m_download->setEnabled(false);
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(m_download, &QPushButton::clicked, this, &PlatformToolsDialog::install);
    connect(m_agree, &QCheckBox::toggled, m_download, &QPushButton::setEnabled);

    askGoogle();
}

bool PlatformToolsDialog::adbMissing()
{
    const QString adb = AdbClient::locate();
    if (!adb.isEmpty() && adb != QLatin1String("adb"))
        {
            return !QFileInfo::exists(adb);
        }
    return QStandardPaths::findExecutable("adb").isEmpty();
}

void PlatformToolsDialog::askGoogle()
{
    QNetworkRequest request(PlatformTools::repositoryUrl());
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("androidprocmon"));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(30000);
    QNetworkReply *reply = m_network.get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]()
    {
        reply->deleteLater();
        QString error = reply->error() == QNetworkReply::NoError ? QString() : reply->errorString();
        if (error.isEmpty())
            {
                m_package = PlatformTools::parse(reply->readAll(), PlatformTools::hostOs(), &error);
            }
        if (!m_package.isValid())
            {
                m_status->setText(tr("Could not find out from Google which version is the latest: %1<br>"
                                     "Platform-Tools can also be downloaded from <a href=\"%2\">Google's page</a>, "
                                     "and set in Settings.").arg(error.toHtmlEscaped(), PlatformTools::pageUrl().toString()));
                return;
            }
        const QString dir = AppPaths::dataDir();
        const QString installed = PlatformTools::installedVersion(dir);
        QString status = tr("Platform-Tools %1 (%2 MB) goes into %3.")
                         .arg(m_package.version, QString::number(m_package.size / 1048576.0, 'f', 1),
                              QDir::toNativeSeparators(dir + "/platform-tools").toHtmlEscaped());
        if (installed == m_package.version)
            {
                status += " " + tr("It is there already: downloading it again only replaces it.");
            }
        else if (!installed.isEmpty())
            {
                status += " " + tr("Version %1, downloaded before, is replaced.").arg(installed);
            }
        if (!installed.isEmpty())
            {
                status += " " + tr("Its adb is stopped for that, and with it what runs on the phone now (top, logcat).");
            }
        m_status->setText(status + "<br><br>" + tr("Google's terms for it:"));
        m_terms->setPlainText(m_package.license);
        m_terms->show();
        m_agree->setEnabled(true);
    });
}

void PlatformToolsDialog::install()
{
    const QString title = tr("Android platform-tools");
    const QString dir = AppPaths::dataDir();
    if (!QDir().mkpath(dir))
        {
            QMessageBox::warning(this, title, tr("Could not make the folder %1").arg(QDir::toNativeSeparators(dir)));
            return;
        }
    const QString zip = dir + "/" + m_package.url.fileName();
    QString error;
    switch (Download::toFile(this, title, tr("Downloading Platform-Tools %1...").arg(m_package.version), m_package.url,
                             zip, m_package.size, QCryptographicHash::Sha1, m_package.sha1, &error))
        {
        case Download::Result::Done:
            break;
        case Download::Result::Stopped:
            return;
        case Download::Result::Failed:
            QMessageBox::warning(this, title, tr("The download failed: %1").arg(error));
            return;
        case Download::Result::WrongFile:
            QMessageBox::warning(this, title, tr("The downloaded file is not the one Google states (its checksum differs), "
                                                 "so it was thrown away. Try again later."));
            return;
        }
    error = unpack(zip);
    QFile::remove(zip);
    if (!error.isEmpty())
        {
            QMessageBox::warning(this, title, error);
            return;
        }

    const QString adb = PlatformTools::adbIn(dir);
    QSettings().setValue("adbPath", adb);
    emit adbChanged(adb);
    QMessageBox::information(this, title, tr("Platform-Tools %1 is ready, and is the adb used from now on:<br>%2<br><br>"
                                             "Settings > adb Path changes it back.")
                             .arg(m_package.version, QDir::toNativeSeparators(adb).toHtmlEscaped()));
    accept();
}

QString PlatformToolsDialog::unpack(const QString &zip)
{
    const QString dir = AppPaths::dataDir();
    const QString fresh = dir + "/platform-tools.new";
    QDir(fresh).removeRecursively();
    QString error = ZipArchive::extract(zip, fresh);
    if (error.isEmpty() && !QFileInfo::exists(PlatformTools::adbIn(fresh)))
        {
            error = tr("The downloaded zip has no adb in it");
        }
    if (!error.isEmpty())
        {
            QDir(fresh).removeRecursively();
            return tr("Could not unpack Platform-Tools: %1").arg(error);
        }
    // the adb server started from the old copy keeps it open (on Windows it cannot be deleted then)
    const QString old = PlatformTools::adbIn(dir);
    if (QFileInfo::exists(old))
        {
            QProcess::execute(old, {"kill-server"});
            QDir(dir + "/platform-tools").removeRecursively();
            if (QFileInfo::exists(dir + "/platform-tools"))
                {
                    QDir(fresh).removeRecursively();
                    return tr("Could not remove the old %1: is a program still using it?")
                           .arg(QDir::toNativeSeparators(dir + "/platform-tools"));
                }
        }
    if (!QDir().rename(fresh + "/platform-tools", dir + "/platform-tools"))
        {
            QDir(fresh).removeRecursively();
            return tr("Could not put Platform-Tools in %1").arg(QDir::toNativeSeparators(dir));
        }
    QDir(fresh).removeRecursively();
    return QString();
}
