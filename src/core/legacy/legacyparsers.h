/* Author: Yuriy Kuzin
 * Legacy parsers moved verbatim out of adbViewer (phase 0 of the refactor).
 * Behaviour is pinned by golden tests in tests/; don't change logic here without updating them.
 */
#ifndef LEGACYPARSERS_H
#define LEGACYPARSERS_H

#include <QByteArray>
#include <QList>
#include <QStandardItemModel>
#include <QString>
#include <QStringList>
#include <functional>

namespace legacy {

//executes adb command (arguments string like "-s serial shell ...") and returns merged output
using CommandRunner = std::function<QString(const QString &adbCommand)>;

struct LogcatChunk
{
    QString appendText;
    QString simpleMatchesHtml;
    QStringList regexpMatchesHtml;
    QStringList regexpPayloads;
};

struct DumpsysLines
{
    bool valid = false;
    QString headerLine;
    QString dataLine;
};

struct TopDetection
{
    QString topVersion;
    QString topCommand;
};

int headerIdByName(const QStandardItemModel *model, const QString &columnName);
QStringList parseAdbDevices(const QString &result);
LogcatChunk filterLogcatLines(const QList<QByteArray> &rawLines, bool filterEnabled, bool useRegexp, const QString &condition);
void parseTopProcessList(QString result, const QString &topVersion, const QStringList &policyList, QStandardItemModel *model);
int buildTopMonitorHeaders(QString result, QString resulttotalcpu, const QString &topVersion, QStandardItemModel *model);
int parseTopMonitorChunk(QString appendText, const QString &dt, const QString &topVersion, const QString &filter, const QString &serial,
                         const QStringList &policyList, int &totalCPUcolumnCounter, QString &totalCPUBuffer,
                         QStandardItemModel *model, const CommandRunner &run);
void writeStatCSVFile(QString filepath, QString appendFileName, QString logLine, QString headersList);
DumpsysLines parseDumpsysMeminfo(QString result, const QString &appName, const QString &dt);
void appendDumpsysRow(const QString &headerLine, const QString &dataLine, QStandardItemModel *model);
void modelRowToCsv(const QStandardItemModel *model, int rowj, QString &headersList, QString &logLine, QString &pidcur, QString &namecur);
TopDetection detectTop(const QString &serial, const QString &resultSDKVersion, const QString &currentTopCommand, const CommandRunner &run);

} // namespace legacy

#endif // LEGACYPARSERS_H
