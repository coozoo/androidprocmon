/* PlatformTools and ZipArchive: Google's package index, the zip unpacked (no network) */
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QTest>
#include "platformtools.h"
#include "ziparchive.h"
#include "testutil.h"

namespace {
QString fixturePath(const QString &name)
{
    return testutil::testsDir() + "/fixtures/platformtools/" + name;
}

QByteArray repository()
{
    QFile f(fixturePath("repository2-3.xml"));
    if (!f.open(QIODevice::ReadOnly))
        {
            qFatal("missing fixture repository2-3.xml");
        }
    return f.readAll();
}
}

class TestPlatformTools : public QObject
{
    Q_OBJECT
private slots:
    // the fixture is Google's index cut short, with a beta (channel-1) Platform-Tools 38 put first
    void stablePackageForEachSystem_data()
    {
        QTest::addColumn<QString>("os");
        QTest::addColumn<QString>("url");
        QTest::addColumn<qint64>("size");
        QTest::addColumn<QByteArray>("sha1");
        QTest::newRow("linux") << "linux" << "https://dl.google.com/android/repository/platform-tools_r37.0.3-linux.zip"
                               << qint64(9571024) << QByteArray("e1579b288a7ae4e9bc28dedec6a154d78b3c04ed");
        QTest::newRow("macosx") << "macosx" << "https://dl.google.com/android/repository/platform-tools_r37.0.3-darwin.zip"
                                << qint64(16597626) << QByteArray("d48920e2650321710b4d15d3acd9e277d59cd55b");
        QTest::newRow("windows") << "windows" << "https://dl.google.com/android/repository/platform-tools_r37.0.3-win.zip"
                                 << qint64(8188601) << QByteArray("7fea85bc18d0480bc81d3603952d666f49496e5a");
    }
    void stablePackageForEachSystem()
    {
        QFETCH(QString, os);
        QFETCH(QString, url);
        QFETCH(qint64, size);
        QFETCH(QByteArray, sha1);
        QString error;
        const PlatformTools::Package package = PlatformTools::parse(repository(), os, &error);
        QVERIFY2(package.isValid(), qPrintable(error));
        QCOMPARE(package.version, QString("37.0.3"));
        QCOMPARE(package.url.toString(), url);
        QCOMPARE(package.size, size);
        QCOMPARE(package.sha1, sha1);
        // the stable package's own terms, not the preview's
        QVERIFY(package.license.startsWith("Terms and Conditions"));
        QVERIFY(!package.license.contains("Preview"));
    }

    void nothingUsable()
    {
        QString error;
        QVERIFY(!PlatformTools::parse(repository(), "haiku", &error).isValid());
        QVERIFY(error.contains("37.0.3"));
        error.clear();
        QVERIFY(!PlatformTools::parse("<sdk:sdk-repository xmlns:sdk=\"x\"/>", "linux", &error).isValid());
        QVERIFY(!error.isEmpty());
        error.clear();
        QVERIFY(!PlatformTools::parse("<html><body>Bad gateway", "linux", &error).isValid());
        QVERIFY(!error.isEmpty());
        // no terms, no download
        QByteArray noTerms = repository();
        noTerms.replace("uses-license ref=\"android-sdk-license\"", "uses-license ref=\"missing\"");
        error.clear();
        QVERIFY(!PlatformTools::parse(noTerms, "linux", &error).isValid());
        QVERIFY(!error.isEmpty());
    }

    void unpack()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QCOMPARE(ZipArchive::extract(fixturePath("platform-tools-test.zip"), dir.path()), QString());
        const QString adb = dir.path() + "/platform-tools/adb";
        QFile file(adb);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray line = "#!/bin/sh\necho \"Android Debug Bridge version 1.0.41\"\n";
        QCOMPARE(file.readAll(), line.repeated(20));
        QFile lib(dir.path() + "/platform-tools/lib64/libc++.so");
        QVERIFY(lib.open(QIODevice::ReadOnly));
        QCOMPARE(lib.size(), qint64(256 * 64));
        QCOMPARE(PlatformTools::installedVersion(dir.path()), QString("37.0.3"));
        QCOMPARE(PlatformTools::installedVersion(dir.path() + "/none"), QString());
#ifndef Q_OS_WIN
        QCOMPARE(PlatformTools::adbIn(dir.path()), adb);
        QVERIFY(QFileInfo(adb).isExecutable());
        QVERIFY(!QFileInfo(dir.path() + "/platform-tools/source.properties").isExecutable());
        QCOMPARE(QFileInfo(dir.path() + "/platform-tools/lib64/libc++.so.1").symLinkTarget(),
                 QFileInfo(lib).absoluteFilePath());
#endif
        // unpacked again over itself (a newer version in the same place)
        QCOMPARE(ZipArchive::extract(fixturePath("platform-tools-test.zip"), dir.path()), QString());
    }

    void refuse()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString inside = dir.path() + "/in";
        QVERIFY(ZipArchive::extract(fixturePath("escape.zip"), inside).contains("outside"));
        QVERIFY(!QFileInfo::exists(dir.path() + "/outside"));
        QVERIFY(!ZipArchive::extract(fixturePath("escape-link.zip"), inside).isEmpty());
        QVERIFY(!QFileInfo::exists(inside + "/platform-tools/passwd"));
        // was a known bug: an absolute target joined to the link's folder looked inside ("platform-tools//bin/sh")
        QVERIFY(!ZipArchive::extract(fixturePath("escape-link-absolute.zip"), inside).isEmpty());
        QVERIFY(!QFileInfo(inside + "/platform-tools/adb").isSymLink());
        // a link made through an earlier link: inside by its name, outside where it ends up
        const QString chain = dir.path() + "/chain/in";
        QVERIFY(ZipArchive::extract(fixturePath("escape-link-chain.zip"), chain).contains("outside"));
        QVERIFY(!QFileInfo::exists(dir.path() + "/chain/escaped.txt"));
        QVERIFY(!QFileInfo::exists(dir.path() + "/escaped.txt"));
        QVERIFY(!ZipArchive::extract(fixturePath("damaged.zip"), inside).isEmpty());
        QVERIFY(!ZipArchive::extract(fixturePath("repository2-3.xml"), inside).isEmpty());
        QVERIFY(!ZipArchive::extract(fixturePath("missing.zip"), inside).isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestPlatformTools)
#include "tst_platformtools.moc"
