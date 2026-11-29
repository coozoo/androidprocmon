/* ReleaseCheck: release tags and GitHub's answer about the latest release (no network) */
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTest>
#include "releasecheck.h"

class TestReleaseCheck : public QObject
{
    Q_OBJECT
private slots:
    void releaseTags()
    {
        QVersionNumber version;
        QString built;
        // the form of this project's release tags (build_all.yml)
        QVERIFY(ReleaseCheck::parseTag("0.92-202509071541_refs/heads/main", &version, &built));
        QCOMPARE(version, QVersionNumber(0, 92));
        QCOMPARE(built, QString("202509071541"));
        QVERIFY(!ReleaseCheck::parseTag("nightly", &version, &built));
        // built later, or a later version, is newer; an earlier one, a foreign tag, the same one are not
        QVERIFY(ReleaseCheck::isNewer("0.92-202611281902_refs/heads/main", "0.92-202509071541_refs/heads/main"));
        QVERIFY(ReleaseCheck::isNewer("0.93-202601010000", "0.92-202611281902"));
        QVERIFY(!ReleaseCheck::isNewer("0.91-202612010000", "0.92-202509071541"));
        QVERIFY(!ReleaseCheck::isNewer("0.92-202509071541_refs/heads/main", "0.92-202509071541_refs/heads/main"));
        QVERIFY(!ReleaseCheck::isNewer("latest", "0.92-202509071541"));
        // a build that is no release never takes one for newer
        QVERIFY(!ReleaseCheck::isNewer("0.92-202611281902", QString()));
        // test builds carry no tag
        QVERIFY(ReleaseCheck::currentTag().isEmpty());
    }

    void releaseFromGitHub()
    {
        const auto asset = [](const QString &name, int size, const QString &digest = QString())
        {
            QJsonObject file{{"name", name}, {"size", size}, {"browser_download_url", "https://example.org/" + name}};
            if (!digest.isEmpty())
                {
                    file.insert("digest", digest);
                }
            return file;
        };
        const QJsonObject answer
        {
            {"tag_name", "0.93-202612011200_refs/heads/main"},
            {"name", "Release CI 0.93-202612011200 refs/heads/main"},
            {"html_url", "https://github.com/coozoo/androidprocmon/releases/tag/x"},
            {"draft", false},
            {"body", "* Help menu (abc1234)"},
            {"assets", QJsonArray{asset("androidprocmon_0.93-202612011205_WIN64_setup.exe", 123, "sha256:ABCDEF"),
                                  asset("androidprocmon_0.93-202612011205_WIN64.zip", 456),
                                  asset("Android_Process_Monitor-x86_64.AppImage", 789),
                                  asset("Android_Process_Monitor-x86_64.AppImage.zsync", 10),
                                  asset("androidprocmon_0.93.dmg", 11)}},
        };
        const ReleaseCheck::Release release = ReleaseCheck::parse(QJsonDocument(answer).toJson());
        QVERIFY(release.isValid());
        QCOMPARE(release.version, QString("0.93"));
        QCOMPARE(release.built, QString("202612011200"));
        QCOMPARE(release.notes, QString("* Help menu (abc1234)"));
        QCOMPARE(release.assets.size(), 5);
        // the files told apart by how their names end (as the updater asks for them)
        const ReleaseCheck::Asset *setup = release.assetEndingWith("_WIN64_setup.exe");
        QVERIFY(setup);
        QCOMPARE(setup->sha256, QByteArray("abcdef"));
        QCOMPARE(release.assetEndingWith("_WIN64.zip")->size, qint64(456));
        // not the .zsync next to it
        QCOMPARE(release.assetEndingWith("-x86_64.AppImage")->name, QString("Android_Process_Monitor-x86_64.AppImage"));
        // a draft, or an answer that is no release, is none
        QJsonObject draft = answer;
        draft.insert("draft", true);
        QVERIFY(!ReleaseCheck::parse(QJsonDocument(draft).toJson()).isValid());
        QVERIFY(!ReleaseCheck::parse("{\"message\": \"Not Found\"}").isValid());
    }
};

QTEST_GUILESS_MAIN(TestReleaseCheck)
#include "tst_releasecheck.moc"
