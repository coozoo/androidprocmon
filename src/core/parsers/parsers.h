/* Author: Yuriy Kuzin
 * Parsers of adb/top/dumpsys/logcat output, moved verbatim out of adbViewer.
 * Behaviour is pinned by golden tests in tests/; don't change logic here without updating them.
 */
#ifndef PARSERS_H
#define PARSERS_H

#include <QByteArray>
#include <QList>
#include <QStandardItemModel>
#include <QString>
#include <QStringList>
#include <functional>

namespace parsers {

//executes adb command (arguments string like "-s serial shell ...") and returns merged output
using CommandRunner = std::function<QString(const QString &adbCommand)>;

struct LogcatChunk
{
    //the chunk's lines (trimmed, no empty ones), and the same joined, each ending with '\n'
    QStringList lines;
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
LogcatChunk filterLogcatLines(const QList<QByteArray> &rawLines, bool filterEnabled, bool useRegexp, const QString &condition);
void parseTopProcessList(QString result, const QString &topVersion, const QStringList &policyList, QStandardItemModel *model);
//output of a stream that ends every frame with a marker line (the process list's auto-update):
//takes the whole frames out of buffer, the start of the next one stays there
QStringList takeFrames(QString &buffer, const QString &marker);
int buildTopMonitorHeaders(QString result, QString resulttotalcpu, const QString &topVersion, QStandardItemModel *model);
int parseTopMonitorChunk(QString appendText, const QString &dt, const QString &topVersion, const QString &filter, const QString &serial,
                         const QStringList &policyList, int &totalCPUcolumnCounter, QString &totalCPUBuffer,
                         QStandardItemModel *model, const CommandRunner &run);
void writeStatCSVFile(QString filepath, QString appendFileName, QString logLine, QString headersList);
DumpsysLines parseDumpsysMeminfo(QString result, const QString &appName, const QString &dt);
void appendDumpsysRow(const QString &headerLine, const QString &dataLine, QStandardItemModel *model);
void modelRowToCsv(const QStandardItemModel *model, int rowj, QString &headersList, QString &logLine, QString &pidcur, QString &namecur);
TopDetection detectTop(const QString &serial, const QString &resultSDKVersion, const QString &currentTopCommand, const CommandRunner &run);

} // namespace parsers

#endif // PARSERS_H
