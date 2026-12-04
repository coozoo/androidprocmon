/* Author: Yuriy Kuzin
 * genarated by qt just a few string are mine (actually half of strings :) )
 */
#include "mainwindow.h"
#include "apmlog.h"
#include "apppaths.h"
#include <QApplication>
#include <QTranslator>
#include <QSettings>
#include <QDebug>
#include <QDateTime>
#include <QLoggingCategory>

const QString APP_VERSION = "0.96";

void qtLogger(QtMsgType type, const QMessageLogContext &context, const QString &msg)
{
    QByteArray localMsg = msg.toLocal8Bit();
    const char *file = context.file ? context.file : "";
    const char *function = context.function ? context.function : "";
    QByteArray timestampBytes = QDateTime::currentDateTime().toString(Qt::DateFormat::ISODate).toUtf8();
    const char *timestamp = timestampBytes.constData();
    const char *level = "n/a";

    switch (type)
    {
    case QtDebugMsg:
        level = "DEBUG";
        break;
    case QtInfoMsg:
        level = "INFO";
        break;
    case QtWarningMsg:
        level = "WARNING";
        break;
    case QtCriticalMsg:
        level = "CRITICAL";
        break;
    case QtFatalMsg:
        level = "FATAL";
        break;
    }

    fprintf(stderr, "%s [%s] %s (%s:%u, %s)\n",
            timestamp, level, localMsg.constData(), file, context.line, function);
}


int main(int argc, char *argv[])
{
    qInstallMessageHandler(qtLogger);
    QApplication a(argc, argv);
    qCInfo(lcApp).noquote() << "Locale:" << QLocale::system().name();
    // .qm files are embedded by CONFIG += embed_translations under :/i18n
    QTranslator translator;
    if (translator.load(QLocale(), "androidprocmon", "_", ":/i18n"))
        {
            a.installTranslator(&translator);
            qCInfo(lcApp).noquote() << "Translation loaded:" << translator.filePath();
        }
    else
        {
            qCInfo(lcApp).noquote() << "No translation for" << QLocale().name() << "- using built-in English";
        }
    QString platform = "";
    Q_UNUSED(platform)
#if __GNUC__
#if __x86_64__
    platform = "-64bit";
#endif
#endif
    a.setProperty("appversion", APP_VERSION + platform);
    a.setProperty("appname", "Android Process Monitor");
#ifdef Q_OS_LINUX
    a.setWindowIcon(QIcon(":/images/appicon256.png"));
#endif

    qCInfo(lcApp).noquote() << a.property("appname").toString() << a.property("appversion").toString();
    QString settingsDir = AppPaths::configDir();
#ifdef Q_OS_WIN
    //older versions kept their files next to the program, which an installed program can't write
    for (const QString &name : AppPaths::migrateConfig(qApp->applicationDirPath(), settingsDir))
        {
            qCInfo(lcApp).noquote() << "Moved to" << settingsDir + ":" << name;
        }
#endif
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,settingsDir);
    QApplication::setOrganizationName("ini");
    QApplication::setApplicationName("androidprocmon");
    QLoggingCategory::setFilterRules("*.debug=true\nqt.*.debug=false");
    MainWindow w;
    w.setWindowTitle(a.property("appname").toString() + " " + a.property("appversion").toString());
    w.showMaximized();

    return a.exec();
}
