/* Pins legacy::parseTopProcessList (Process List section) */
#include <QStandardItemModel>
#include <QTest>
#include "legacyparsers.h"
#include "testutil.h"
#include "toppipeline.h"
#include "topversions.h"

class TestTopProcList : public QObject
{
    Q_OBJECT
private slots:
    void golden_data()
    {
        QTest::addColumn<QString>("fixture");
        QTest::addColumn<QString>("topVersion");
        QTest::addColumn<QString>("golden");
        QTest::newRow("android8 real path") << "android8_toybox073/real_proclist.txt" << topversions::android8NoBusybox << "topproclist_android8_real";
        QTest::newRow("android8 toybox branch") << "android8_toybox073/toybox_proclist.txt" << topversions::toybox073 << "topproclist_android8_toybox";
        QTest::newRow("old empty version") << "synthetic/old_proclist.txt" << topversions::oldEmpty << "topproclist_old_empty";
        QTest::newRow("old invalid argument") << "synthetic/old_proclist.txt" << topversions::oldInvalid << "topproclist_old_invalid";
        QTest::newRow("busybox") << "synthetic/busybox_proclist.txt" << topversions::busybox << "topproclist_busybox";
    }
    void golden()
    {
        QFETCH(QString, fixture);
        QFETCH(QString, topVersion);
        QFETCH(QString, golden);
        QStandardItemModel model;
        legacy::parseTopProcessList(testutil::fixture(fixture), topVersion, toppipeline::policyList, &model);
        APM_COMPARE_GOLDEN(golden, "topVersion=[" + testutil::esc(topVersion) + "]\n" + testutil::dumpModel(&model));
    }

    // known bug: the phone is detected as busybox, busybox is missing, the list is empty
    void bug_android8RealPathHasNoHeaders()
    {
        QStandardItemModel model;
        legacy::parseTopProcessList(testutil::fixture("android8_toybox073/real_proclist.txt"), topversions::android8NoBusybox,
                                    toppipeline::policyList, &model);
        QEXPECT_FAIL("", "busybox misdetected on toybox 0.7.x (see topdetect bug)", Continue);
        QVERIFY(legacy::headerIdByName(&model, "pid") == 0);
    }
};

QTEST_GUILESS_MAIN(TestTopProcList)
#include "tst_topproclist.moc"
