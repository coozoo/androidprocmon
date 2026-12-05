/* Helpers shared by the tests: fixtures, golden files, model dumps.
 *
 * Golden files live in tests/golden/. To (re)generate them run a test with
 * APM_UPDATE_GOLDEN=1 in the environment, then review the diff before committing:
 * a golden file is the pinned behaviour of the parsers.
 */
#ifndef TESTUTIL_H
#define TESTUTIL_H

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QStandardItemModel>
#include <QStringList>
#include <QTest>

namespace testutil {

inline QString testsDir()
{
    return QStringLiteral(APM_TESTS_DIR);
}

inline QString fixture(const QString &relPath)
{
    QFile f(testsDir() + "/fixtures/" + relPath);
    if (!f.open(QIODevice::ReadOnly))
        {
            qFatal("missing fixture %s", qPrintable(relPath));
        }
    return QString::fromUtf8(f.readAll());
}

// .chunks file: one JSON string per line, each is one read of the streaming process
inline QStringList chunks(const QString &relPath)
{
    QStringList result;
    const QStringList lines = fixture(relPath).split('\n', Qt::SkipEmptyParts);
    for (const QString &line : lines)
        {
            const QJsonArray arr = QJsonDocument::fromJson("[" + line.toUtf8() + "]").array();
            if (arr.size() != 1 || !arr.at(0).isString())
                {
                    qFatal("bad chunk line in %s", qPrintable(relPath));
                }
            result.append(arr.at(0).toString());
        }
    return result;
}

// visible escapes so whitespace, \r and escape codes show up in golden files
inline QString esc(const QString &s)
{
    QString out;
    for (const QChar c : s)
        {
            if (c == '\\') out += "\\\\";
            else if (c == '\n') out += "\\n";
            else if (c == '\r') out += "\\r";
            else if (c == '\t') out += "\\t";
            else if (c.unicode() < 0x20) out += QString("\\x%1").arg(int(c.unicode()), 2, 16, QChar(u'0'));
            else out += c;
        }
    return out;
}

// header row then one line per row; each cell is i:<int>, d:<double> (number items), s:<text> or <none>
inline QString dumpModel(const QStandardItemModel *model)
{
    QStringList lines;
    QStringList headers;
    for (int c = 0; c < model->columnCount(); c++)
        {
            QStandardItem *h = model->horizontalHeaderItem(c);
            headers << (h ? "[" + esc(h->text()) + "]" : QString("<none>"));
        }
    lines << QString("columns=%1 rows=%2").arg(model->columnCount()).arg(model->rowCount());
    lines << "H | " + headers.join(" | ");
    for (int r = 0; r < model->rowCount(); r++)
        {
            QStringList cells;
            for (int c = 0; c < model->columnCount(); c++)
                {
                    QStandardItem *item = model->item(r, c);
                    if (!item)
                        {
                            cells << "<none>";
                            continue;
                        }
                    const QVariant v = item->data(Qt::DisplayRole);
                    if (v.typeId() == QMetaType::Int)
                        cells << "i:" + QString::number(v.toInt());
                    else if (v.typeId() == QMetaType::Double)
                        cells << "d:" + QString::number(v.toDouble());
                    else
                        cells << "s:" + esc(v.toString());
                }
            lines << QString::number(r) + " | " + cells.join(" | ");
        }
    return lines.join('\n') + '\n';
}

// compare with tests/golden/<name>.txt, or write it when APM_UPDATE_GOLDEN=1
inline bool checkGolden(const QString &name, const QString &actual, QString *message)
{
    const QString path = testsDir() + "/golden/" + name + ".txt";
    if (qEnvironmentVariableIntValue("APM_UPDATE_GOLDEN") == 1)
        {
            QDir().mkpath(QFileInfo(path).absolutePath());
            QFile f(path);
            if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate))
                {
                    *message = "can't write " + path;
                    return false;
                }
            f.write(actual.toUtf8());
            return true;
        }
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        {
            *message = "missing golden file " + path + " (run with APM_UPDATE_GOLDEN=1)";
            return false;
        }
    const QString expected = QString::fromUtf8(f.readAll());
    if (expected == actual)
        {
            return true;
        }
    const QStringList e = expected.split('\n');
    const QStringList a = actual.split('\n');
    for (int i = 0; i < qMax(e.size(), a.size()); i++)
        {
            const QString el = i < e.size() ? e[i] : "<eof>";
            const QString al = i < a.size() ? a[i] : "<eof>";
            if (el != al)
                {
                    *message = QString("%1 differs at line %2\n  expected: %3\n  actual:   %4").arg(path).arg(i + 1).arg(el, al);
                    break;
                }
        }
    return false;
}

// counts Qt's "QProcess: Destroyed while process (...) is still running." while it lives: a process left to be
// killed with its owner (QTest::failOnWarning is Qt 6.3)
class ProcessLeftRunning
{
public:
    ProcessLeftRunning()
    {
        count() = 0;
        previous() = qInstallMessageHandler(handler);
    }
    ~ProcessLeftRunning() { qInstallMessageHandler(previous()); }
    int warnings() const { return count(); }

private:
    static int &count()
    {
        static int n = 0;
        return n;
    }
    static QtMessageHandler &previous()
    {
        static QtMessageHandler handlerBefore = nullptr;
        return handlerBefore;
    }
    static void handler(QtMsgType type, const QMessageLogContext &context, const QString &message)
    {
        if (message.contains("Destroyed while process"))
            {
                ++count();
            }
        if (previous())
            {
                previous()(type, context, message);
            }
    }
};

} // namespace testutil

#define APM_COMPARE_GOLDEN(name, actual) \
    do { \
        QString apmGoldenMessage; \
        if (!testutil::checkGolden((name), (actual), &apmGoldenMessage)) \
            QFAIL(qPrintable(apmGoldenMessage)); \
    } while (false)

#endif // TESTUTIL_H
