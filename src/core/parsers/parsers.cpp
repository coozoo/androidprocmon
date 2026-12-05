/* Author: Yuriy Kuzin
 * Parsers of adb/top/dumpsys/logcat output, moved verbatim out of adbViewer.
 * Behaviour is pinned by golden tests in tests/; don't change logic here without updating them.
 */
#include "parsers.h"
#include "apmlog.h"

#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QRegularExpression>
#include <QTextStream>
#include <cmath>
#include <limits>


//compiled once (they were built again for every column, chunk or line); const, so shared safely
namespace {
const QRegularExpression kBusyboxMemUnit("(\\d)m(\\d)");
const QRegularExpression kBusyboxBraces("\\{.+\\} (.+)");
const QRegularExpression kBusyboxBrackets("\\[(.+)\\]");
const QRegularExpression kBusyboxAt("(.+)@.+");
const QRegularExpression kBusyboxCommandTail("(\\d+\\s+\\d+\\s+\\d+\\.\\d+\\s+[^\\s]+\\s).+");
//a whole value with decimals, "2.3" (not a part of a name)
const QRegularExpression kDecimalValue("^\\d+\\.\\d+$");
const QRegularExpression kDumpsysUnknown("Unknown\\W\\s{10,}");
const QRegularExpression kDumpsysInnerSpace("(\\S)\\s(\\S)");
const QRegularExpression kSpaces("\\s+");

//the logcat filter's regexp, compiled again only when the condition changes (it was for every chunk)
const QRegularExpression &filterRegexp(const QString &pattern)
{
    thread_local QRegularExpression reg;
    if (reg.pattern() != pattern)
        {
            reg.setPattern(pattern);
        }
    return reg;
}
}

namespace parsers {

/* same logic as adbViewer::getHeaderIDbyNameOf*: case-insensitive *contains* match
 * return: id of column or -1 if not found
 */
int headerIdByName(const QStandardItemModel *model, const QString &columnName)
{
    for (int i = 0; i < model->columnCount(); i++)
        {
            if (model->headerData(i, Qt::Horizontal).toString().toLower().contains(columnName.toLower()))
                {
                    return i;
                }
        }
    return -1;
}

/* from adbViewer::updateText
 * rawLines - lines as returned by QProcess::readLine()
 */
LogcatChunk filterLogcatLines(const QList<QByteArray> &rawLines, bool filterEnabled, bool useRegexp, const QString &condition)
{
    LogcatChunk chunk;
    //collected and joined once (adding every line to the text copied all of it again)
    QStringList simpleMatches;
    //just to minimize conditios inside while
    bool simpleMatchesActive = (filterEnabled && !useRegexp && condition != "");
    chunk.lines.reserve(rawLines.size());
    foreach (const QByteArray &rawLine, rawLines)
        {
            QString line = rawLine.trimmed();
            if (line != "")
                {
                    if (simpleMatchesActive && line.contains(condition))
                        {
                            //the line as text: "<0>", "&" stay what they are
                            simpleMatches.append("<html><font color=\"orange\">" + line.toHtmlEscaped() + "</font></html>" + "<br>");
                        }
                    chunk.lines.append(line);
                }
        }
    chunk.appendText = chunk.lines.isEmpty() ? QString("") : chunk.lines.join('\n') + '\n';
    if (simpleMatchesActive && !simpleMatches.isEmpty())
        {
            chunk.simpleMatchesHtml = simpleMatches.join(QString());
        }
    if (filterEnabled && useRegexp && condition != "" && chunk.appendText != "")
        {

            const QRegularExpression &reg = filterRegexp(condition);

            QRegularExpressionMatchIterator i = reg.globalMatch(chunk.appendText);
            if (i.isValid())
                {
                    while (i.hasNext())
                        {
                            QRegularExpressionMatch match = i.next();
                            chunk.regexpMatchesHtml.append("<html><font color=\"orange\">" + match.captured(1).trimmed().toHtmlEscaped() + "</font></html>");
                            //what follows "bundle" (all of it when there is none: -1 cut off its first 5 characters)
                            const QString captured = match.captured(1);
                            const int bundle = int(captured.indexOf("bundle", 0, Qt::CaseInsensitive));
                            chunk.regexpPayloads.append((bundle < 0 ? captured : captured.mid(bundle + 6)).trimmed());
                        }
                }
        }
    return chunk;
}

/* from adbViewer::getProcesslist
 * result - output of top -n 1 -d 1 (flavor specific options)
 */
void parseTopProcessList(QString result, const QString &topVersion, const QStringList &policyList, QStandardItemModel *model)
{
    //one more stupud thing to handle bug with column names
    result.replace("S[%CPU]", "S %CPU ");
    //another stupid thing for busybox only
    if (topVersion.toLower().contains("busybox"))
        {
            result.replace(kBusyboxMemUnit, "\\1m \\2");
            //busybox shows command instead names so this attempt to get names from command
            //change column name
            result.replace(" COMMAND", " Name");
            //set of shitty rules to remove shit
            result.replace(kBusyboxBraces, "\\1");
            result.replace(kBusyboxBrackets, "\\1");
            result.replace(kBusyboxAt, "\\1");
            result.replace(kBusyboxCommandTail, "\\1");
        }
    QStringList allprocesses;
    allprocesses.append(result.split("\n"));
    //qDebug()<<allprocesses;

    //stupid handler of old android stupid behaviour
    //pcyColID to handling old top empty policy
    //(column in some strings simply empty so you've got less columns then header)
    //really it's not funny in old busybox policy it's state and it can contain spaces
    int pcyColID = -1;
    int vszColID = -1;
    int rowj = 0;
    int columnHeaderCount = 0;
    foreach (const QString &str, allprocesses)
        {
            QString destr = str;
            destr.replace("\r", "").replace("\n", "");
            //qDebug() << QString("%1").arg(destr);
            //stupid way to remove all spaces
            while (destr.contains("  "))
                {
                    destr.replace(QString("  "), QString(" "));
                }
            //and remove one space if it's left at the beggining of string
            if (destr.left(1) == " ")
                {
                    destr = destr.right(destr.length() - 1);
                }

            //qDebug() << destr.split(" ");
            //now we have only one space between each column
            QStringList valuesList = destr.split(" ", Qt::SkipEmptyParts);
            if (valuesList.count() >= 1)
                {
                    //first string supposed to be pid (int value)
                    //if it's true than we got column with data
                    //it's no 100% way but at least good to check before start
                    bool ok;
                    int first = valuesList[0].toInt(&ok);
                    Q_UNUSED(first)
                    //and we need don't miss a header which start from PID word
                    if (ok || valuesList[0].toLower() == "pid")
                        {
                            int coli = 0;
                            //for each column of one process
                            foreach (const QString &col, valuesList)
                                {
                                    if (valuesList[0].toLower() == "pid")
                                        {
                                            //if it's header than add headers to tableview
                                            columnHeaderCount = valuesList.count();
                                            model->setHorizontalHeaderItem(coli, new QStandardItem(QString(col)));
                                            //find and remember pcy column ID we will need it later
                                            if (col.toLower() == "pcy")
                                                {
                                                    pcyColID = coli;
                                                }
                                            if (col.toLower() == "vsz")
                                                {
                                                    vszColID = coli;
                                                }
                                        }
                                    else
                                        {
                                            //if it's process data row
                                            QString columnvalue = col;
                                            //qDebug()<<columnvalue.left(columnvalue.length()-1)<<columnvalue.right(1);

                                            /* top returns data in kB I'm not sure maybe possible cases in MB and GB
                                             * so if the last charachter in column is K simply remove it
                                             * if M and G multiply them accordingly
                                             * */
                                            if (columnvalue.right(1) == "K" || columnvalue.right(1) == "M" || columnvalue.right(1) == "G" || columnvalue.right(1) == "m")
                                                {
                                                    bool leftOK;
                                                    int floatplaces = 0;
                                                    //convert number to int works fine for oder androids
                                                    double leftvalue = columnvalue.left(columnvalue.length() - 1).toInt(&leftOK);
                                                    //if not ok then try to convert it as double
                                                    if (!leftOK)
                                                        {
                                                            //get amount of numbers after dot, i've seen only one, but who knows..
                                                            if (columnvalue.left(columnvalue.length() - 1).split(".").count() > 1)
                                                                {
                                                                    floatplaces = columnvalue.left(columnvalue.length() - 1).split(".")[1].length();
                                                                }
                                                            leftvalue = columnvalue.left(columnvalue.length() - 1).toDouble(&leftOK);

                                                        }

                                                    if (leftOK && leftvalue != 0)
                                                        {
                                                            if (columnvalue.right(1) == "K")
                                                                {
                                                                    columnvalue.replace("K", "");
                                                                }
                                                            else if (columnvalue.right(1) == "M")
                                                                {
                                                                    columnvalue = QString::number(leftvalue * 1024, 'f', floatplaces);
                                                                }
                                                            else if (columnvalue.right(1) == "G")
                                                                {
                                                                    columnvalue = QString::number(leftvalue * 1024 * 1024, 'f', floatplaces);
                                                                }
                                                            else if (columnvalue.right(1) == "m")
                                                                {
                                                                    columnvalue = QString::number(leftvalue * 1024, 'f', floatplaces);
                                                                }

                                                        }
                                                    //sure 0 it's a special case when we need simply to remove letter
                                                    else if (leftOK && leftvalue == 0)
                                                        {
                                                            if (columnvalue.right(1) == "K")
                                                                {
                                                                    columnvalue.replace("K", "");
                                                                }
                                                            else if (columnvalue.right(1) == "M")
                                                                {
                                                                    columnvalue.replace("M", "");
                                                                }
                                                            else if (columnvalue.right(1) == "G")
                                                                {
                                                                    columnvalue.replace("G", "");
                                                                }
                                                        }

                                                }
                                            // another stupid thing if we got more columns with data then actuall in header
                                            // yes it's possible because some process names contain a space...
                                            if (coli >= columnHeaderCount)
                                                {
                                                    // some weird minuses and we are appending current value to previous column with adding spaceS
                                                    QString prevvalue = model->data(model->index(rowj - 1, columnHeaderCount - 1)).toString();
                                                    model->setItem(rowj - 1, columnHeaderCount - 1, new QStandardItem(QString(prevvalue + " " + columnvalue)));
                                                    model->removeColumns(columnHeaderCount, 1);
                                                    //cout<<prevvalue<<columnvalue<<Qt::endl;
                                                }
                                            else
                                                {
                                                    //actually don't wanna fix it a lot just handle out and as result policy will be a bit incorrect
                                                    if (topVersion.toLower().contains("busybox") && vszColID != -1 && coli == vszColID)
                                                        {
                                                            bool ok;
                                                            int temp = columnvalue.toInt(&ok);
                                                            Q_UNUSED(temp)
                                                            if (!ok)
                                                                {
                                                                    coli--;
                                                                }
                                                        }
                                                    // yes here it is pcy column id we are expecting to get bg or fg values
                                                    // if it's something else then replace it with - and go to the next column of table
                                                    //if(pcyColID!=-1 && coli==pcyColID && (columnvalue!="bg" && columnvalue!="fg" && columnvalue!="unk"))
                                                    if (pcyColID != -1 && coli == pcyColID && !policyList.contains(columnvalue))
                                                        {

                                                            model->setItem(rowj - 1, coli, new QStandardItem(QString("-")));
                                                            coli++;
                                                        }
                                                    // insert data  into table accordingly to type as number or string
                                                    bool isnumber;
                                                    int columnvaluenumber = columnvalue.toInt(&isnumber);
                                                    if (isnumber)
                                                        {
                                                            QStandardItem *numberitem = new QStandardItem();
                                                            numberitem->setData(QVariant(columnvaluenumber), Qt::DisplayRole);
                                                            model->setItem(rowj - 1, coli, numberitem);
                                                        }
                                                    else
                                                        {
                                                            model->setItem(rowj - 1, coli, new QStandardItem(QString(columnvalue)));
                                                        }

                                                }


                                        }

                                    coli++;
                                }

                            rowj++;
                        }
                }

        }
}

/* from adbViewer::startProcessTopStat
 * result - header line output, resulttotalcpu - total cpu line output
 * fills model headers, return: amount of total CPU columns (totalCPUcolumnCounter)
 */
QStringList takeFrames(QString &buffer, const QString &marker)
{
    QStringList frames;
    int from = 0;
    while (true)
        {
            const int at = buffer.indexOf(marker, from);
            //the marker as a line of its own, "\r\n" or "\n" after it (adb turns \n into \r\n on old Androids)
            const int lineEnd = at < 0 ? -1 : buffer.indexOf('\n', at);
            if (lineEnd < 0)
                {
                    break;
                }
            frames << buffer.mid(from, at - from);
            from = lineEnd + 1;
        }
    buffer.remove(0, from);
    return frames;
}

int buildTopMonitorHeaders(QString result, QString resulttotalcpu, const QString &topVersion, QStandardItemModel *model)
{
    int totalCPUcolumnCounter = 0;
                    result.replace("S[%CPU]", "S %CPU ");
                    if (topVersion.toLower().contains("toybox"))
                        {
                            result.replace(" NAME", " NAME #THR");
                        }
                    else if (topVersion.toLower().contains("busybox"))
                        {
                            result.replace(" COMMAND", " Name RSS #THR");
                        }

                    //another stupid thing for busybox only
                    //QStringList allprocesses;
                    //allprocesses.append(result.split("\n"));
                    result = result.trimmed();
                    while (result.contains("  "))
                        {
                            result.replace(QString("  "), QString(" "));
                        }
                    //QStringList allprocesses;
                    //allprocesses.append(result.split("\n"));
                    resulttotalcpu = resulttotalcpu.trimmed();
                    while (resulttotalcpu.contains("  "))
                        {
                            resulttotalcpu.replace(QString("  "), QString(" "));
                        }

                    qCDebug(lcMonitor).noquote() << result;
                    qCDebug(lcMonitor).noquote() << resulttotalcpu;
                    //make table headers for total CPU system, user...
                    QString resulttotalcpuHeaders;
                    if (topVersion == "")
                        {
                            foreach (QString str, resulttotalcpu.split(" "))
                                {
                                    if (str != "" && !str.contains("%"))
                                        {
                                            resulttotalcpuHeaders = resulttotalcpuHeaders + "CPU(" + str + ") ";
                                            totalCPUcolumnCounter++;
                                        }
                                }
                        }
                    else if (topVersion.toLower().contains("toybox"))
                        {
                            foreach (QString str, resulttotalcpu.split(" "))
                                {
                                    if (str != "" && str.contains("%"))
                                        {
                                            resulttotalcpuHeaders = resulttotalcpuHeaders + "CPU(" + str.split("%")[1] + ") ";
                                            totalCPUcolumnCounter++;
                                        }
                                }
                        }
                    else if (topVersion.toLower().contains("busybox"))
                        {
                            foreach (QString str, resulttotalcpu.replace("CPU:", "").split(" "))
                                {
                                    if (str != "" && !str.contains("%"))
                                        {
                                            resulttotalcpuHeaders = resulttotalcpuHeaders + "CPU(" + str + ") ";
                                            totalCPUcolumnCounter++;
                                        }
                                }
                        }
                    //add time header
                    result = "Time " + resulttotalcpuHeaders + result;
                    qCDebug(lcMonitor).noquote() << result;
                    // and now add all headers to table view
                    QStringList headersList = result.split(" ");
                    if (headersList.count() >= 1)
                        {
                            int coli = 0;
                            foreach (const QString &col, headersList)
                                {
                                    model->setHorizontalHeaderItem(coli, new QStandardItem(QString(col)));
                                    coli++;
                                }
                        }
    return totalCPUcolumnCounter;
}

/* from adbViewer::processTopStatUpdateText
 * appendText - chunk read from streaming top, dt - timestamp (Timestamp::now())
 * return: row index appended to model or -1 if chunk produced no row
 */
int parseTopMonitorChunk(QString appendText, const QString &dt, const QString &topVersion, const QString &filter, const QString &serial,
                         const QStringList &policyList, int &totalCPUcolumnCounter, QString &totalCPUBuffer,
                         QStandardItemModel *model, const CommandRunner &run)
{
    qCDebug(lcMonitor).noquote() << appendText;
    //pcyColID to handling old top empty policy
    int pcyColID = headerIdByName(model, "PCY");
    int vszColID = headerIdByName(model, "VSZ");
    if (topVersion.toLower().contains("busybox"))
        {
            appendText.replace(kBusyboxMemUnit, "\\1m \\2");
            //busybox shows command instead names so this attempt to get names from command
            //change column name
            appendText.replace(" COMMAND", " Name");
            //set of shitty rules to remove shit
            appendText.replace(kBusyboxBraces, "\\1");
            appendText.replace(kBusyboxBrackets, "\\1");
            appendText.replace(kBusyboxAt, "\\1");
            appendText.replace(kBusyboxCommandTail, "\\1");
        }

    if (!appendText.contains(serial))
        {
            QString totalCPULoadString = "";
            QString appTopLine = "";
            //get system CPU
            foreach (QString str, appendText.split("\n"))
                {
                    if ((str.contains("System") && str.contains("User")) || (str.contains("sys") && (str.contains("user") || str.contains("usr"))))
                        {
                            totalCPULoadString = str.left(str.indexOf("\n"));

                            qCDebug(lcMonitor).noquote() << "totalCPULoadString" << totalCPULoadString;
                            totalCPULoadString = totalCPULoadString.replace("CPU:", "").trimmed();
                        }
                    else if (str.contains(filter))
                        {
                            appTopLine = str.left(str.indexOf("\n"));
                        }
                }
            //little bit stupid way
            //I'm pretty sure ot will fail in some cases
            if (totalCPUcolumnCounter > 0)
                {
                    QString totalCPUdataline = "";
                    if (totalCPULoadString != "")
                        {
                            totalCPULoadString = totalCPULoadString.trimmed();
                            while (totalCPULoadString.contains("  "))
                                {
                                    totalCPULoadString.replace(QString("  "), QString(" "));
                                }
                            if (topVersion == "")
                                {
                                    foreach (QString str, totalCPULoadString.split(" "))
                                        {

                                            if (str.contains("%"))
                                                //if(str.right(1)=="%")
                                                {
                                                    totalCPUdataline = totalCPUdataline + str.replace("%", "").replace(",", "") + " ";
                                                }
                                        }
                                }
                            else
                                {
                                    foreach (QString str, totalCPULoadString.split(" "))
                                        {

                                            if (str.contains("%"))
                                                {
                                                    totalCPUdataline = totalCPUdataline + str.split("%")[0] + " ";
                                                }
                                        }
                                }
                            totalCPUBuffer = totalCPUdataline;

                        }
                }
            //sometimes I catch some bug when no data columns
            //not sure what's input but suppose this will handle out this
            if (totalCPUBuffer.count(" ")!=totalCPUcolumnCounter)
                {
                    totalCPUBuffer = QString(" ").repeated(totalCPUcolumnCounter);
                }
            //appendText=appendText.left(appendText.indexOf("\n"));
            //parse process data
            if (appTopLine != "")
                {
                    appTopLine = appTopLine.trimmed();
                    while (appTopLine.contains("  "))
                        {
                            appTopLine.replace(QString("  "), QString(" "));
                        }



                    appTopLine = dt + " " + totalCPUBuffer + appTopLine;
                    qCDebug(lcMonitor).noquote() << "appTopLine" << appTopLine;

                    QStringList valuesList = appTopLine.split(" ");
                    if (valuesList.count() >= 1)
                        {
                            int rowj = model->rowCount();
                            int columncount = model->columnCount() - 1;
                            //qDebug()<<columncount<<"_____________________";
                            int coli = 0;
                            foreach (const QString &col, valuesList)
                                {
                                    QString columnvalue = col;
                                    if (coli == 0)
                                        {
                                            columnvalue.replace("_", " ");
                                        }
                                    //qDebug()<<columnvalue.left(columnvalue.length()-1)<<columnvalue.right(1);
                                    if (columnvalue.right(1) == "K" || columnvalue.right(1) == "M" || columnvalue.right(1) == "G" || columnvalue.contains("%") || columnvalue.right(1) == "m")
                                        {
                                            int floatplaces = 0;
                                            bool leftOK;
                                            double leftvalue = columnvalue.left(columnvalue.length() - 1).toInt(&leftOK);
                                            //if not ok then try to convert it as double
                                            if (!leftOK)
                                                {
                                                    //get amount of numbers after dot, i've seen only one, but who knows..
                                                    if (columnvalue.left(columnvalue.length() - 1).split(".").count() > 1)
                                                        {
                                                            floatplaces = columnvalue.left(columnvalue.length() - 1).split(".")[1].length();
                                                        }
                                                    leftvalue = columnvalue.left(columnvalue.length() - 1).toDouble(&leftOK);

                                                }
                                            if (leftOK && leftvalue != 0)
                                                {
                                                    if (columnvalue.right(1) == "K")
                                                        {
                                                            columnvalue.replace("K", "");
                                                        }
                                                    else if (columnvalue.right(1) == "M")
                                                        {
                                                            columnvalue = QString::number(leftvalue * 1024, 'f', floatplaces);
                                                        }
                                                    else if (columnvalue.right(1) == "G")
                                                        {
                                                            columnvalue = QString::number(leftvalue * 1024 * 1024, 'f', floatplaces);
                                                        }
                                                    else if (columnvalue.right(1) == "m")
                                                        {
                                                            columnvalue = QString::number(leftvalue * 1024, 'f', floatplaces);
                                                        }
                                                    else if (columnvalue.right(1) == "%")
                                                        {
                                                            columnvalue.replace("%", "");
                                                        }
                                                    else if (columnvalue.contains("%") && columnvalue.right(1) != "%")
                                                        {
                                                            columnvalue = columnvalue.split("%")[0];
                                                        }

                                                }
                                            else if (leftOK && leftvalue == 0)
                                                {
                                                    if (columnvalue.right(1) == "K")
                                                        {
                                                            columnvalue.replace("K", "");
                                                        }
                                                    else if (columnvalue.right(1) == "M")
                                                        {
                                                            columnvalue.replace("M", "");
                                                        }
                                                    else if (columnvalue.right(1) == "G")
                                                        {
                                                            columnvalue.replace("G", "");
                                                        }
                                                    else if (columnvalue.right(1) == "%")
                                                        {
                                                            columnvalue.replace("%", "");
                                                        }
                                                }

                                        }
                                    if (coli > columncount)
                                        {
                                            QString prevvalue = model->data(model->index(rowj, coli - (coli - columncount))).toString();
                                            model->setItem(rowj, coli - (coli - columncount), new QStandardItem(QString(prevvalue + " " + columnvalue)));
                                        }
                                    else
                                        {
                                            if (topVersion.toLower().contains("busybox") && vszColID != -1 && coli == vszColID)
                                                {
                                                    bool ok;
                                                    int temp = columnvalue.toInt(&ok);
                                                    Q_UNUSED(temp)
                                                    if (!ok)
                                                        {
                                                            coli--;
                                                        }
                                                }
                                            //if(pcyColID!=-1 && coli==pcyColID && (columnvalue!="bg" && columnvalue!="fg"  && columnvalue!="unk"))
                                            if (pcyColID != -1 && coli == pcyColID && !policyList.contains(columnvalue))
                                                {

                                                    model->setItem(rowj, coli, new QStandardItem(QString("-")));
                                                    coli++;
                                                }
                                            //a number sorts as one: whole, or with its decimals as top gave them (2.3 %CPU)
                                            bool isnumber;
                                            const int columnvaluenumber = columnvalue.toInt(&isnumber);
                                            const QRegularExpressionMatch decimal = kDecimalValue.match(columnvalue);
                                            if (isnumber)
                                                {
                                                    QStandardItem *numberitem = new QStandardItem();
                                                    numberitem->setData(QVariant(columnvaluenumber), Qt::DisplayRole);
                                                    model->setItem(rowj, coli, numberitem);
                                                }
                                            else if (decimal.hasMatch())
                                                {
                                                    //"3.0G" scaled to 3145728.0 stays a whole number
                                                    const double value = columnvalue.toDouble();
                                                    QStandardItem *numberitem = new QStandardItem();
                                                    if (value == std::floor(value) && std::abs(value) <= std::numeric_limits<int>::max())
                                                        {
                                                            numberitem->setData(QVariant(int(value)), Qt::DisplayRole);
                                                        }
                                                    else
                                                        {
                                                            numberitem->setData(QVariant(value), Qt::DisplayRole);
                                                        }
                                                    model->setItem(rowj, coli, numberitem);
                                                }
                                            else
                                                {
                                                    model->setItem(rowj, coli, new QStandardItem(QString(columnvalue)));
                                                }

                                        }

                                    coli++;
                                }
                            //really soon I will end up with my own memoory parser... I thoutght top parsing will be easier..
                            if (topVersion.toLower().contains("busybox"))
                                {
                                    QString rsscommand = "-s " + serial + " shell cat /proc/" + model->data(model->index(rowj, headerIdByName(model, "PID"))).toString() + "/status|grep RSS|grep -Eo '[0-9]{1,50}'";
                                    QString resultrss;
                                    resultrss = run(rsscommand);
                                    resultrss = resultrss.trimmed();
                                    model->setItem(rowj, headerIdByName(model, "RSS"), new QStandardItem(QString(resultrss)));
                                }
                            if (topVersion.toLower().contains("busybox") || topVersion.toLower().contains("toybox"))
                                {
                                    QString thrcommand = "-s " + serial + " shell ls /proc/" + model->data(model->index(rowj, headerIdByName(model, "PID"))).toString() + "/task|wc -l";
                                    QString resultthr;
                                    resultthr = run(thrcommand);
                                    resultthr = resultthr.trimmed();
                                    model->setItem(rowj, headerIdByName(model, "#THR"), new QStandardItem(QString(resultthr)));
                                }
                            return rowj;
                        }
                }
        }
    return -1;
}

/* from adbViewer::writeStatCSV
 * filepath - directory (with trailing /) where csv is placed
 */
void writeStatCSVFile(QString filepath, QString appendFileName, QString logLine, QString headersList)
{
    if (!QDir(filepath).exists())
        {
            qCDebug(lcStorage).noquote() << "Creating stats dir:" << filepath;
            if (QDir().mkpath(filepath))
                {
                    qCDebug(lcStorage).noquote() << "Creating succesfull!";
                }
            else
                {
                    qCWarning(lcStorage).noquote() << "unable to create:" << filepath;
                }
        }
    else
        {
            qCDebug(lcStorage).noquote() << "Directory alredy exists:" << filepath;
        }
    filepath = filepath + appendFileName + ".csv";
    bool exists = false;
    if (!QFile(filepath).exists())
        {
            exists = false;
        }
    else
        {
            exists = true;
        }
    QFile outFile(filepath);
    //read current amount of columns
    //maybe it will be better to use some in memory map  for performance
    //so if some problems will be here i will use QMap as cache for column amount
    if (exists)
        {
            if (!outFile.open(QIODevice::ReadOnly | QIODevice::Text))return;
            int filecolumns = QString(outFile.readLine()).split(",").count();
            outFile.close();
            int inputcolumns = headersList.split(",").count();
            if (inputcolumns > filecolumns)
                {
                    //int addcommaamount=inputcolumns-filecolumns;
                    //call rewrite file
                    //the old rows under the new header, each on its line; the file is replaced only once all is written
                    QSaveFile newFile(filepath);
                    if (!(outFile.open(QIODevice::ReadOnly | QIODevice::Text) && newFile.open(QIODevice::WriteOnly | QIODevice::Text)))return;
                    {
                        QTextStream textdata(&outFile);
                        QTextStream textStream(&newFile);
                        textStream << headersList << "\n";
                        textdata.readLine();
                        while (!textdata.atEnd())
                            {
                                textStream << textdata.readLine() << "\n";
                            }
                        textStream.flush();
                    }
                    outFile.close();
                    if (!newFile.commit())
                        {
                            qCWarning(lcStorage).noquote() << "unable to rewrite" << filepath + ":" << newFile.errorString();
                            return;
                        }
                }
        }
    if (!outFile.open(QIODevice::WriteOnly | QIODevice::Append))return;
    QTextStream textStream(&outFile);
    if (!exists)
        {
            textStream << headersList << Qt::endl << logLine << Qt::endl;
        }
    else
        {
            textStream << logLine << Qt::endl;
        }
    outFile.close();
}

/* from adbViewer::on_dumpsysProcTimer
 * result - output of dumpsys meminfo <appName>, dt - timestamp (Timestamp::now())
 */
DumpsysLines parseDumpsysMeminfo(QString result, const QString &appName, const QString &dt)
{
    DumpsysLines lines;
    if (!result.toLower().contains("no process found") && result != "")
        {
            //system_server's meminfo has no "** MEMINFO in pid" line: its table starts at the "Pss" header
            const bool noMeminfoLine = !result.contains("MEMINFO in pid");
            result.replace(kDumpsysUnknown, "Unknown:    0   ");
            result.replace(kDumpsysInnerSpace, "\\1_\\2");
            //result=result.trimmed();
            while (result.contains("  "))
                {
                    result.replace(QString("  "), QString(" "));
                }
            //qDebug()<<result;
            QStringList resultStringList;
            foreach (QString str, result.split("\n", Qt::SkipEmptyParts))
                {
                    resultStringList.append(str.trimmed());
                }
            QString dataLine = dt + "," + appName + ",";
            QString headerLine = "Time,Name,";

            //where in meminfo's output the line is, and in which table after the memory usage
            enum class Section { None, BigHeader, AfterBigHeader, AfterMemoryUsage };
            enum class SubSection { None, AppSummary, Objects, Sql };
            Section currentsection = Section::None;
            SubSection subcurrentsection = SubSection::None;
            //the App Summary's column names, from its header line for the lines below it (it was a function static:
            //kept between calls, shared by any two callers)
            QStringList appSummaryHeaders;
            QString customsubheader = "";
            QStringList bigheaderList = QStringList();
            int headerstrflag = 0;
            foreach (QString str, resultStringList)
                {

                    qCDebug(lcMonitor).noquote() << str;
                    if (noMeminfoLine && currentsection == Section::None && headerstrflag == 0 && str.startsWith("Pss "))
                        {
                            currentsection = Section::BigHeader;
                        }
                    if (str.toLower().contains("pid") && str.contains(appName))
                        {
                            QStringList columnsStrings = str.split("_");
                            for (int columni = 0; columni < columnsStrings.count() - 1; columni++)
                                {
                                    if (columnsStrings[columni].toLower() == "pid")
                                        {
                                            bool ok;
                                            int first = columnsStrings[columni + 1].toInt(&ok);
                                            Q_UNUSED(first)
                                            if (ok)
                                                {
                                                    headerLine = headerLine + "pid,";
                                                    dataLine = dataLine + columnsStrings[columni + 1] + ",";
                                                }
                                            currentsection = Section::BigHeader;
                                        }

                                }
                        }

                    //can failed if some section missed
                    if (currentsection == Section::BigHeader && !str.contains("----") && str.split(" ").count() > 1)
                        {
                            if (headerstrflag < 1)
                                {
                                    bigheaderList = str.split(" ");

                                }
                            else
                                {
                                    if (str.split(" ").count() == bigheaderList.count())
                                        {
                                            for (int i = 0; i < bigheaderList.count(); i++)
                                                {
                                                    bigheaderList[i] = bigheaderList[i] + "_" + str.split(" ")[i];
                                                }
                                        }
                                }
                            headerstrflag++;
                        }
                    else if (currentsection == Section::BigHeader && str.contains("----"))
                        {
                            currentsection = Section::AfterBigHeader;
//                if(bigheaderList.count()>0)
//                {
//                    headerLine=headerLine+bigheaderList.join(",")+",";
//                }

                        }
                    else if (currentsection == Section::AfterBigHeader && bigheaderList.count() > 0)
                        {
                            QStringList valuesafterbigheader = str.split(" ");

                            //a number past the header's last column has no name: left out
                            for (int valueid = 0; valueid < valuesafterbigheader.count(); valueid++)
                                {
                                    if (valueid > 0 && valueid <= bigheaderList.count())
                                        {
                                            headerLine = headerLine + valuesafterbigheader[0] + "|" + bigheaderList[valueid - 1] + ",";
                                            dataLine = dataLine + valuesafterbigheader[valueid] + ",";
                                        }

                                }
                            if (str.contains("TOTAL"))
                                {
                                    currentsection = Section::AfterMemoryUsage;
                                }

                        }
                    else if (currentsection == Section::AfterMemoryUsage)
                        {
                            // --- DYNAMIC APP_SUMMARY PARSING FIXED ---

                            if (subcurrentsection == SubSection::None && str.toLower().contains("app_summary"))
                            {
                                subcurrentsection = SubSection::AppSummary;
                                appSummaryHeaders.clear();
                            }
                            else if (subcurrentsection == SubSection::AppSummary && appSummaryHeaders.isEmpty())
                            {
                                // This is the header line, e.g. "Pss(KB) Rss(KB)"
                                appSummaryHeaders = str.simplified().split(kSpaces);
                            }
                            else if (subcurrentsection == SubSection::AppSummary && str.contains("------"))
                            {
                                // skip the dashed line
                            }
                            else if (subcurrentsection == SubSection::AppSummary)
                            {
                                // Handle TOTAL line (may appear after main rows)
                                if (str.contains("TOTAL"))
                                {
                                    // Example: TOTAL_PSS: 699389 TOTAL_RSS: 619779 TOTAL_SWAP_PSS: 322743
                                    QStringList totalTokens = str.simplified().split(kSpaces);
                                    for (int i = 0; i < totalTokens.size(); ++i)
                                    {
                                        if (totalTokens[i].contains(":"))
                                        {
                                            QString header = "App_Summary|" + totalTokens[i].left(totalTokens[i].length() - 1); // Remove ':'
                                            headerLine += header + ",";
                                            if (i + 1 < totalTokens.size())
                                                dataLine += totalTokens[i + 1] + ",";
                                        }
                                    }
                                    subcurrentsection = SubSection::None;
                                    appSummaryHeaders.clear();
                                }
                                // Handle regular App_Summary rows
                                else
                                {
                                    QStringList tokens = str.simplified().split(kSpaces);
                                    if (!tokens.isEmpty())
                                    {
                                        QString rowLabel = tokens[0];
                                        if (rowLabel.endsWith(":"))
                                            rowLabel.chop(1); // remove trailing ':'
                                        for (int i = 1; i < tokens.size() && i <= appSummaryHeaders.size(); ++i)
                                        {
                                            headerLine += QString("App_Summary|%1|%2,").arg(rowLabel, appSummaryHeaders[i - 1]);
                                            dataLine += tokens[i] + ",";
                                        }
                                    }
                                }
                            }

                            if (subcurrentsection == SubSection::None && str.contains("Objects"))
                                {
                                    subcurrentsection = SubSection::Objects;
                                    customsubheader = str;
                                }
                            else if (subcurrentsection == SubSection::Objects && str.contains(":"))
                                {
                                    foreach (QString node, str.split(" "))
                                        {
                                            if (node.contains(":"))
                                                {
                                                    headerLine = headerLine + customsubheader + "|" + node.left(node.length() - 1) + ",";
                                                }
                                            else
                                                {
                                                    dataLine = dataLine + node + ",";
                                                }
                                        }
                                }
                            else if (subcurrentsection == SubSection::Objects && !str.contains(":"))
                                {
                                    subcurrentsection = SubSection::None;
                                }

                            if (subcurrentsection == SubSection::None && str.contains("SQL"))
                                {
                                    subcurrentsection = SubSection::Sql;
                                    customsubheader = str;
                                }
                            else if (subcurrentsection == SubSection::Sql && str.contains(":"))
                                {
                                    foreach (QString node, str.split(" "))
                                        {
                                            if (node.contains(":"))
                                                {
                                                    headerLine = headerLine + customsubheader + "|" + node.left(node.length() - 1) + ",";
                                                }
                                            else
                                                {
                                                    dataLine = dataLine + node + ",";
                                                }
                                        }
                                }
                            else if (subcurrentsection == SubSection::Sql && !str.contains(":"))
                                {
                                    subcurrentsection = SubSection::None;
                                }


                        }




                }

            //the comma after the last value (lastIndexOf() was true even without one)
            if (headerLine.endsWith(','))
                {
                    headerLine.chop(1);
                }
            if (dataLine.endsWith(','))
                {
                    dataLine.chop(1);
                }


            qCDebug(lcMonitor).noquote() << headerLine;
            qCDebug(lcMonitor).noquote() << dataLine;
            lines.valid = true;
            lines.headerLine = headerLine;
            lines.dataLine = dataLine;
        }
    return lines;
}

/* from adbViewer::on_dumpsysProcTimer: fill in table */
void appendDumpsysRow(const QString &headerLine, const QString &dataLine, QStandardItemModel *model)
{
            QStringList headerLineList = headerLine.split(",");
            QStringList dataLineList = dataLine.split(",");
            //check if more than time and process name in result
            if (headerLineList.count() > 2 && dataLineList.count() == headerLineList.count())
                {

                    int rowj = model->rowCount();
                    int coli = 0;
                    foreach (const QString &headerstr, headerLineList)
                        {
                            //the whole name: by a part of it "GL_mtrack|Pss_Total" went into the "EGL_mtrack|Pss_Total" column
                            int headerID = -1;
                            for (int column = 0; column < model->columnCount() && headerID == -1; ++column)
                                {
                                    if (model->headerData(column, Qt::Horizontal).toString().compare(headerstr, Qt::CaseInsensitive) == 0)
                                        {
                                            headerID = column;
                                        }
                                }
                            if (headerID == -1)
                                {
                                    headerID = model->columnCount();
                                    model->setHorizontalHeaderItem(headerID, new QStandardItem(QString(headerstr)));

                                }

                            bool isnumber;
                            QString columnvalue = dataLineList[coli];
                            int columnvaluenumber = columnvalue.toInt(&isnumber);
                            if (isnumber)
                                {
                                    QStandardItem *numberitem = new QStandardItem();
                                    numberitem->setData(QVariant(columnvaluenumber), Qt::DisplayRole);
                                    model->setItem(rowj, headerID, numberitem);
                                }
                            else
                                {
                                    model->setItem(rowj, headerID, new QStandardItem(QString(columnvalue)));
                                }
                            coli++;


                        }
                }
                else
            {
                qCWarning(lcMonitor)<<"Data mismatch --- "<<"headerLineList.count():"<<headerLineList.count()<<"; dataLineList.count():"<<dataLineList.count();
                }
}

/* from adbViewer::getDeviceInfo
 * currentTopCommand - topCommand before detection (it is kept in some branches)
 */
TopDetection detectTop(const QString &serial, const QString &resultSDKVersion, const QString &currentTopCommand, const CommandRunner &run)
{
    QString topCommand = currentTopCommand;
    QString commandTopVersion = "-s " + serial;
    QString resultTopVersion;
    //try old top only if anroid older than 8
    int andver = resultSDKVersion.toInt();
    if (andver < 26)
        {
            resultTopVersion = run(commandTopVersion + " shell top --version").simplified();
            topCommand = " top ";
        }
    else
        {
            resultTopVersion = run(commandTopVersion + " shell top --version 2>&1|grep -iv unrecognized|head -1").simplified();
            if (resultTopVersion.toLower().contains("toybox") && resultTopVersion.contains("0.7."))
                {
                    //try maybe we have busybox
                    QString resultBusyboxVersion = run(commandTopVersion + " shell busybox top --version 2>&1|grep -iv unrecognized|head -1").simplified();
                    //a real busybox answers with its banner "BusyBox v1.xx ...", the shell's
                    //"busybox: not found" is no busybox
                    if (resultBusyboxVersion.toLower().contains("busybox v"))
                        {
                            resultTopVersion = resultBusyboxVersion;
                            topCommand = " busybox top ";
                        }
                    else
                        {
                            //no busybox: toybox top it is, with its batch mode bug
                            topCommand = " top ";
                        }
                }
            else
                {
                    topCommand = " top ";
                }
        }
    //just to be sure that default it contains top
    if (topCommand == "")
        {
            topCommand = " top ";
        }
    TopDetection detection;
    detection.topVersion = resultTopVersion;
    detection.topCommand = topCommand;
    return detection;
}

/* from adbViewer::processTopStatUpdateText / on_dumpsysProcTimer (identical blocks)
 * builds comma separated header and data line of one model row, this is what goes to csv and charts
 */
void modelRowToCsv(const QStandardItemModel *model, int rowj, QString &headersList, QString &logLine, QString &pidcur, QString &namecur)
{
    for (int i = 0; i < model->columnCount(); i++)
        {
            headersList = headersList + model->headerData(i, Qt::Horizontal).toString() + ",";

            if (model->hasIndex(rowj, i))
                {
                    //qDebug()<<model->index(row ,  i).data();
                    logLine = logLine + model->data(model->index(rowj, i)).toString() + ",";
                }
            //the PID column itself: busybox's PPID (the parent) comes after it and named the file
            if (model->headerData(i, Qt::Horizontal).toString().compare(QLatin1String("pid"), Qt::CaseInsensitive) == 0)
                {
                    pidcur = model->data(model->index(rowj, i)).toString();
                }
            if (model->headerData(i, Qt::Horizontal).toString().toLower().contains(QString("name")))
                {
                    namecur = model->data(model->index(rowj, i)).toString();
                }

        }
    if (headersList != "")
        {
            headersList = headersList.left(headersList.length() - 1);
        }
    if (logLine != "")
        {
            logLine = logLine.left(logLine.length() - 1);
        }
}

} // namespace parsers
