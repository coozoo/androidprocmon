/* ProcessSortFilter: the process list sorted by numbers and by several columns, and filtered */
#include <QStandardItemModel>
#include <QTest>
#include "parsers.h"
#include "processsortfilter.h"
#include "testutil.h"
#include "toppipeline.h"
#include "topversions.h"

namespace {
// column of the proxy's rows, top to bottom
QStringList columnValues(const QAbstractItemModel &model, int column, int rows = -1)
{
    QStringList values;
    const int count = rows < 0 ? model.rowCount() : qMin(rows, model.rowCount());
    for (int row = 0; row < count; ++row)
        values << model.index(row, column).data().toString();
    return values;
}

bool sortedNumbers(const QStringList &values, bool ascending)
{
    for (int i = 1; i < values.size(); ++i)
        {
            const int result = ProcessSortFilter::compareValues(values[i - 1], values[i]);
            if (ascending ? result > 0 : result < 0)
                return false;
        }
    return true;
}
}

class TestProcessSort : public QObject
{
    Q_OBJECT
private slots:
    void numbers()
    {
        double value = 0;
        QVERIFY(ProcessSortFilter::toNumber("195584", &value) && value == 195584);
        QVERIFY(ProcessSortFilter::toNumber("-19", &value) && value == -19);
        QVERIFY(ProcessSortFilter::toNumber("31.4", &value) && value == 31.4);
        QVERIFY(ProcessSortFilter::toNumber("3%", &value) && value == 3);
        QVERIFY(ProcessSortFilter::toNumber("45M", &value) && value == 45.0 * 1024 * 1024);
        QVERIFY(ProcessSortFilter::toNumber("1.5G", &value) && value == 1.5 * 1024 * 1024 * 1024);
        QVERIFY(ProcessSortFilter::toNumber("512k", &value) && value == 512.0 * 1024);
        QVERIFY(!ProcessSortFilter::toNumber("system_server", &value));
        QVERIFY(!ProcessSortFilter::toNumber("fg", &value));
        QVERIFY(!ProcessSortFilter::toNumber("", &value));
        QVERIFY(!ProcessSortFilter::toNumber("M", &value));
        // as text these went wrong: "9" after "10", "3.5" after "31.4"
        QVERIFY(ProcessSortFilter::compareValues("9", "10") < 0);
        QVERIFY(ProcessSortFilter::compareValues("3.5", "31.4") < 0);
        QVERIFY(ProcessSortFilter::compareValues("-20", "0") < 0);
        QVERIFY(ProcessSortFilter::compareValues("1M", "1000K") > 0);
        QVERIFY(ProcessSortFilter::compareValues("5", "abc") < 0);
        QVERIFY(ProcessSortFilter::compareValues("Root", "radio") > 0);
        QCOMPARE(ProcessSortFilter::compareValues("Shell", "shell"), 0);
    }

    void headerClicks()
    {
        QStandardItemModel model;
        model.setHorizontalHeaderLabels({"PID", "USER", "%CPU"});
        ProcessSortFilter proxy;
        proxy.setSourceModel(&model);
        using Key = ProcessSortFilter::SortKey;
        proxy.headerClicked(2, false);
        QCOMPARE(proxy.sortKeys(), (QList<Key>{{"%CPU", Qt::AscendingOrder}}));
        proxy.headerClicked(2, false);
        QCOMPARE(proxy.sortKeys(), (QList<Key>{{"%CPU", Qt::DescendingOrder}}));
        proxy.headerClicked(2, false);
        QCOMPARE(proxy.sortKeys(), (QList<Key>{{"%CPU", Qt::AscendingOrder}}));
        proxy.headerClicked(1, false);
        QCOMPARE(proxy.sortKeys(), (QList<Key>{{"USER", Qt::AscendingOrder}}));
        proxy.headerClicked(2, true);
        QCOMPARE(proxy.sortKeys(), (QList<Key>{{"USER", Qt::AscendingOrder}, {"%CPU", Qt::AscendingOrder}}));
        proxy.headerClicked(2, true);
        QCOMPARE(proxy.sortKeys(), (QList<Key>{{"USER", Qt::AscendingOrder}, {"%CPU", Qt::DescendingOrder}}));
        QCOMPARE(proxy.headerData(2, Qt::Horizontal).toString(), QString("%CPU 2▼"));
        QCOMPARE(proxy.headerData(0, Qt::Horizontal).toString(), QString("PID"));
        proxy.headerClicked(2, true);
        QCOMPARE(proxy.sortKeys(), (QList<Key>{{"USER", Qt::AscendingOrder}}));
        // one key: the header's own indicator, no numbers
        QCOMPARE(proxy.headerData(1, Qt::Horizontal).toString(), QString("USER"));
        // a click on the only key, with Shift: the other way, then unsorted
        proxy.headerClicked(1, true);
        proxy.headerClicked(1, true);
        QVERIFY(proxy.sortKeys().isEmpty());
        QCOMPARE(proxy.primaryColumn(), -1);
    }

    // the real process list of the SM-G930F
    void deviceList()
    {
        QStandardItemModel model;
        parsers::parseTopProcessList(testutil::fixture("android8_toybox073/toybox_proclist.txt"), topversions::toybox073,
                                    toppipeline::policyList, &model);
        ProcessSortFilter proxy;
        proxy.setSourceModel(&model);
        const int pid = parsers::headerIdByName(&model, "pid");
        const int user = parsers::headerIdByName(&model, "user");
        const int res = parsers::headerIdByName(&model, "res");
        const int cpu = parsers::headerIdByName(&model, "%cpu");
        const int name = parsers::headerIdByName(&model, "name");
        // not sorted: the device's order
        QCOMPARE(columnValues(proxy, pid, 3), (QStringList{"8210", "3631", "860"}));

        proxy.headerClicked(pid, false);
        QVERIFY(sortedNumbers(columnValues(proxy, pid), true));
        QCOMPARE(columnValues(proxy, pid, 1), QStringList{"1"});
        proxy.headerClicked(res, false);
        proxy.headerClicked(res, false);
        QVERIFY(sortedNumbers(columnValues(proxy, res), false));
        QCOMPARE(columnValues(proxy, name, 2), (QStringList{"com.google.android.gms", "com.google.android.gm"}));

        // by user, and in each user the busiest first
        proxy.headerClicked(user, false);
        proxy.headerClicked(cpu, true);
        proxy.headerClicked(cpu, true);
        const QStringList users = columnValues(proxy, user);
        const QStringList cpus = columnValues(proxy, cpu);
        for (int i = 1; i < users.size(); ++i)
            {
                QVERIFY2(QString::compare(users[i - 1], users[i], Qt::CaseInsensitive) <= 0, qPrintable(users[i]));
                if (users[i - 1] == users[i])
                    QVERIFY2(ProcessSortFilter::compareValues(cpus[i - 1], cpus[i]) >= 0, qPrintable(cpus[i]));
            }

        // the filter: any column, any case
        proxy.setFilterFixedString("SYSTEM_SERVER");
        QCOMPARE(proxy.rowCount(), 1);
        QCOMPARE(proxy.headerData(0, Qt::Vertical).toInt(), 1);
        proxy.setFilterFixedString("3631");
        // any column: the PID, and also a number elsewhere that has these digits
        QVERIFY(columnValues(proxy, name).contains("system_server"));
        QVERIFY(proxy.rowCount() < 5);
        proxy.setFilterFixedString(QString());
        QCOMPARE(proxy.rowCount(), model.rowCount());
        // was a known bug: the rows a shorter filter let in again stayed in the device's order
        // until the next refresh
        proxy.setFilterText("3631");
        proxy.setFilterText(QString());
        QCOMPARE(columnValues(proxy, user), users);
        QCOMPARE(columnValues(proxy, cpu), cpus);

        // refreshed: emptied and filled again, columns found again by name
        const QList<ProcessSortFilter::SortKey> keys = proxy.sortKeys();
        model.setRowCount(0);
        model.setColumnCount(0);
        parsers::parseTopProcessList(testutil::fixture("android8_toybox073/toybox_proclist.txt"), topversions::toybox073,
                                    toppipeline::policyList, &model);
        proxy.applySort();
        QCOMPARE(proxy.sortKeys(), keys);
        QCOMPARE(columnValues(proxy, user), users);

        // another top with other columns: the keys it lacks wait, the rest sort
        QStandardItemModel old;
        parsers::parseTopProcessList(testutil::fixture("synthetic/old_proclist.txt"), topversions::oldEmpty,
                                    toppipeline::policyList, &old);
        proxy.setSourceModel(&old);
        proxy.setSortKeys({{"USER", Qt::AscendingOrder}, {"CPU%", Qt::DescendingOrder}});
        QCOMPARE(proxy.primaryColumn(), parsers::headerIdByName(&old, "cpu%"));
        QVERIFY(sortedNumbers(columnValues(proxy, parsers::headerIdByName(&old, "cpu%")), false));
    }
};

QTEST_GUILESS_MAIN(TestProcessSort)
#include "tst_processsort.moc"
