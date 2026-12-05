/* TextFile: small files written whole or a line at a time, and a write that fails is told */
#include <QFile>
#include <QTemporaryDir>
#include <QTest>
#include "textfile.h"

class TestTextFile : public QObject
{
    Q_OBJECT
private slots:
    void saveReplaces()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("a.txt");
        QString error;
        QVERIFY(TextFile::save(path, "one\n", &error));
        QVERIFY(TextFile::save(path, "two\n", &error));
        QCOMPARE(TextFile::read(path), QString("two\n"));
        QVERIFY(TextFile::rewrite(path, "x,true\ny,false"));
        QCOMPARE(TextFile::read(path), QString("x,true\ny,false\n"));
        QVERIFY(TextFile::appendLine(path, "z,true"));
        QCOMPARE(TextFile::read(path), QString("x,true\ny,false\nz,true\n"));
    }

    void folderMissing()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("no/such/folder/a.txt");
        QString error;
        QVERIFY(!TextFile::save(path, "x", &error));
        QVERIFY(!error.isEmpty());
        QVERIFY(!TextFile::rewrite(path, "x"));
        QVERIFY(!TextFile::appendLine(path, "x"));
    }

    // was a known bug: only open() was checked, a write that failed (a full disk) was "Saved"
    void diskFull()
    {
        if (!QFile::exists("/dev/full"))
            QSKIP("needs /dev/full (Linux)");
        QString error;
        QVERIFY(!TextFile::save("/dev/full", QByteArray(100000, 'x'), &error));
        QVERIFY(!error.isEmpty());
        QVERIFY(!TextFile::appendLine("/dev/full", "x"));
    }
};

QTEST_GUILESS_MAIN(TestTextFile)
#include "tst_textfile.moc"
