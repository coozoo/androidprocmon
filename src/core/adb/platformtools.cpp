/* Author: Yuriy Kuzin
 */
#include "platformtools.h"

#include <QCoreApplication>
#include <QFile>
#include <QHash>
#include <QXmlStreamReader>

namespace {

const char kRepository[] = "https://dl.google.com/android/repository/";
const char kStableChannel[] = "channel-0";

//one <remotePackage path="platform-tools"> of the index
struct Candidate
{
    PlatformTools::Package package;
    QString licenseRef;
    QString channelRef;
    bool preview = false;
};

//<archive>: the zip for one system
void readArchive(QXmlStreamReader &xml, const QString &hostOs, PlatformTools::Package *package)
{
    PlatformTools::Package archive;
    QString os;
    bool otherArch = false;
    while (xml.readNextStartElement())
        {
            if (xml.name() == QLatin1String("complete"))
                {
                    while (xml.readNextStartElement())
                        {
                            if (xml.name() == QLatin1String("size"))
                                {
                                    archive.size = xml.readElementText().toLongLong();
                                }
                            else if (xml.name() == QLatin1String("checksum"))
                                {
                                    archive.sha1 = xml.readElementText().trimmed().toLatin1().toLower();
                                }
                            else if (xml.name() == QLatin1String("url"))
                                {
                                    archive.url = QUrl(kRepository).resolved(QUrl(xml.readElementText().trimmed()));
                                }
                            else
                                {
                                    xml.skipCurrentElement();
                                }
                        }
                }
            else if (xml.name() == QLatin1String("host-os"))
                {
                    os = xml.readElementText().trimmed();
                }
            else if (xml.name() == QLatin1String("host-arch"))
                {
                    //none so far for platform-tools; one only for another processor is not ours
                    otherArch = xml.readElementText().trimmed() != QLatin1String("x64");
                }
            else
                {
                    xml.skipCurrentElement();
                }
        }
    if (os == hostOs && !otherArch && !package->url.isValid())
        {
            package->url = archive.url;
            package->size = archive.size;
            package->sha1 = archive.sha1;
        }
}

Candidate readPackage(QXmlStreamReader &xml, const QString &hostOs)
{
    Candidate candidate;
    while (xml.readNextStartElement())
        {
            const auto name = xml.name();
            if (name == QLatin1String("revision"))
                {
                    QString major, minor, micro;
                    while (xml.readNextStartElement())
                        {
                            if (xml.name() == QLatin1String("major"))
                                {
                                    major = xml.readElementText().trimmed();
                                }
                            else if (xml.name() == QLatin1String("minor"))
                                {
                                    minor = xml.readElementText().trimmed();
                                }
                            else if (xml.name() == QLatin1String("micro"))
                                {
                                    micro = xml.readElementText().trimmed();
                                }
                            else
                                {
                                    if (xml.name() == QLatin1String("preview"))
                                        {
                                            candidate.preview = true;
                                        }
                                    xml.skipCurrentElement();
                                }
                        }
                    candidate.package.version = major;
                    if (!minor.isEmpty())
                        {
                            candidate.package.version += "." + minor;
                        }
                    if (!micro.isEmpty())
                        {
                            candidate.package.version += "." + micro;
                        }
                }
            else if (name == QLatin1String("uses-license"))
                {
                    candidate.licenseRef = xml.attributes().value("ref").toString();
                    xml.skipCurrentElement();
                }
            else if (name == QLatin1String("channelRef"))
                {
                    candidate.channelRef = xml.attributes().value("ref").toString();
                    xml.skipCurrentElement();
                }
            else if (name == QLatin1String("archives"))
                {
                    while (xml.readNextStartElement())
                        {
                            if (xml.name() == QLatin1String("archive"))
                                {
                                    readArchive(xml, hostOs, &candidate.package);
                                }
                            else
                                {
                                    xml.skipCurrentElement();
                                }
                        }
                }
            else
                {
                    xml.skipCurrentElement();
                }
        }
    return candidate;
}

} // namespace

namespace PlatformTools {

QUrl repositoryUrl()
{
    return QUrl(QString(kRepository) + "repository2-3.xml");
}

QUrl pageUrl()
{
    return QUrl("https://developer.android.com/tools/releases/platform-tools");
}

QString hostOs()
{
#if defined(Q_OS_WIN)
    return "windows";
#elif defined(Q_OS_MACOS)
    return "macosx";
#else
    return "linux";
#endif
}

Package parse(const QByteArray &repositoryXml, const QString &hostOs, QString *error)
{
    const auto fail = [error](const QString &why)
    {
        if (error)
            {
                *error = why;
            }
        return Package();
    };
    QXmlStreamReader xml(repositoryXml);
    QHash<QString, QString> licenses;
    QList<Candidate> candidates;
    while (!xml.atEnd())
        {
            if (xml.readNext() != QXmlStreamReader::StartElement)
                {
                    continue;
                }
            if (xml.name() == QLatin1String("license"))
                {
                    const QString id = xml.attributes().value("id").toString();
                    licenses.insert(id, xml.readElementText().trimmed());
                }
            else if (xml.name() == QLatin1String("remotePackage")
                     && xml.attributes().value("path") == QLatin1String("platform-tools"))
                {
                    candidates << readPackage(xml, hostOs);
                }
        }
    if (xml.hasError())
        {
            return fail(QCoreApplication::translate("PlatformTools", "Google's list of packages is not readable: %1")
                        .arg(xml.errorString()));
        }
    for (const Candidate &candidate : std::as_const(candidates))
        {
            //the stable one: what Android Studio installs unless asked for a preview
            if (candidate.preview || (!candidate.channelRef.isEmpty() && candidate.channelRef != QLatin1String(kStableChannel)))
                {
                    continue;
                }
            if (!candidate.package.url.isValid())
                {
                    return fail(QCoreApplication::translate("PlatformTools", "Google has no Platform-Tools %1 for this system")
                                .arg(candidate.package.version));
                }
            Package package = candidate.package;
            package.license = licenses.value(candidate.licenseRef);
            if (package.license.isEmpty())
                {
                    //nothing is downloaded without its terms shown
                    return fail(QCoreApplication::translate("PlatformTools", "Google's list of packages has no terms for Platform-Tools"));
                }
            return package;
        }
    return fail(QCoreApplication::translate("PlatformTools", "Google's list of packages has no Platform-Tools"));
}

QString adbIn(const QString &dir)
{
#ifdef Q_OS_WIN
    return dir + "/platform-tools/adb.exe";
#else
    return dir + "/platform-tools/adb";
#endif
}

QString installedVersion(const QString &dir)
{
    QFile properties(dir + "/platform-tools/source.properties");
    if (!properties.open(QIODevice::ReadOnly | QIODevice::Text))
        {
            return QString();
        }
    while (!properties.atEnd())
        {
            const QString line = QString::fromUtf8(properties.readLine()).trimmed();
            if (line.startsWith("Pkg.Revision="))
                {
                    return line.mid(int(qstrlen("Pkg.Revision="))).trimmed();
                }
        }
    return QString();
}

} // namespace PlatformTools
