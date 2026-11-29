/* Author: Yuriy Kuzin
 * Google's Android SDK Platform-Tools (adb): which is the latest, and the copy downloaded.
 */
#ifndef PLATFORMTOOLS_H
#define PLATFORMTOOLS_H

#include <QByteArray>
#include <QString>
#include <QUrl>

// adb is Google's: its binaries come under the Android SDK terms, which do not allow passing
// them on with another program. So the program does not include adb; on the user's word it
// downloads Platform-Tools from Google, after showing these terms, into a folder of its own.
//
// What the latest is, Google says in the index Android Studio's SDK manager reads
// (repository2-3.xml): the version, the zip for each system with its size and SHA-1, and the
// terms' text.
namespace PlatformTools {

struct Package
{
    QString version;     // "37.0.3"
    QUrl url;            // the zip for this system
    qint64 size{0};
    QByteArray sha1;     // hex
    QString license;     // the terms' text

    bool isValid() const { return !version.isEmpty() && url.isValid(); }
};

// Google's index of the SDK's packages.
QUrl repositoryUrl();
// Google's page about Platform-Tools.
QUrl pageUrl();

// "windows", "macosx" or "linux": the system, as the index names it.
QString hostOs();

// The stable Platform-Tools for hostOs in Google's index; invalid, with why in error, when
// there is none.
Package parse(const QByteArray &repositoryXml, const QString &hostOs, QString *error = nullptr);

// adb in a platform-tools folder unpacked in dir ("<dir>/platform-tools/adb", adb.exe on Windows).
QString adbIn(const QString &dir);
// The version of Platform-Tools unpacked in dir (from its source.properties); empty when none.
QString installedVersion(const QString &dir);

} // namespace PlatformTools

#endif // PLATFORMTOOLS_H
