/* Drives the legacy top monitor the way adbViewer does:
 * headers (startProcessTopStat) then chunks (processTopStatUpdateText) then csv row (modelRowToCsv)
 */
#ifndef TOPPIPELINE_H
#define TOPPIPELINE_H

#include <QStandardItemModel>
#include <QStringList>
#include "fakerunner.h"
#include "legacyparsers.h"
#include "testutil.h"

namespace toppipeline {

const QStringList policyList = QString("bg,fg,aa,as,ta,rt,rs,unk,error,er").split(",");   // as in adbViewer
const QString serial = "0123456789abcdef";

struct CsvRow
{
    QString headersList;
    QString logLine;
};

struct Result
{
    QString log;              // human readable trace for golden files
    QList<CsvRow> rows;       // what goes to csv file and charts
};

inline Result run(const QString &headerOut, const QString &totalCpuOut, const QStringList &chunks,
                  const QString &topVersion, const QString &filter, FakeRunner &fake)
{
    Result result;
    QStandardItemModel model;
    int totalCPUcolumnCounter = legacy::buildTopMonitorHeaders(headerOut, totalCpuOut, topVersion, &model);
    QString totalCPUBuffer = "";
    QStringList log;
    log << QString("topVersion=[%1] filter=[%2]").arg(testutil::esc(topVersion), filter);
    log << QString("totalCPUcolumnCounter=%1").arg(totalCPUcolumnCounter);
    log << "headers:" << testutil::dumpModel(&model);
    for (int i = 0; i < chunks.size(); i++)
        {
            const QString dt = QString("28/11/2026_19:40:%1").arg(i, 2, 10, QChar('0'));
            int rowj = legacy::parseTopMonitorChunk(chunks[i], dt, topVersion, filter, serial, policyList,
                                                    totalCPUcolumnCounter, totalCPUBuffer, &model, fake.runner());
            log << QString("chunk %1: rowj=%2 totalCPUBuffer=[%3]").arg(i).arg(rowj).arg(testutil::esc(totalCPUBuffer));
            if (rowj >= 0)
                {
                    CsvRow row;
                    QString pidcur, namecur;
                    legacy::modelRowToCsv(&model, rowj, row.headersList, row.logLine, pidcur, namecur);
                    log << "  csv headers: " + testutil::esc(row.headersList);
                    log << "  csv line:    " + testutil::esc(row.logLine);
                    log << "  file: " + testutil::esc(namecur + "_" + pidcur + "_top");
                    result.rows << row;
                }
        }
    log << "final model:" << testutil::dumpModel(&model);
    log << "adb calls:" << fake.calls;
    result.log = log.join('\n') + '\n';
    return result;
}

// split each chunk into single lines (another way QProcess can deliver the same stream)
inline QStringList perLine(const QStringList &chunks)
{
    QStringList out;
    for (const QString &chunk : chunks)
        {
            int start = 0;
            while (start < chunk.size())
                {
                    int nl = chunk.indexOf('\n', start);
                    int end = nl < 0 ? chunk.size() : nl + 1;
                    out << chunk.mid(start, end - start);
                    start = end;
                }
        }
    return out;
}

} // namespace toppipeline

#endif // TOPPIPELINE_H
