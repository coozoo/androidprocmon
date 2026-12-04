/* Author: Yuriy Kuzin
 * Chart rule math, moved out of chartManager.
 * Behaviour is pinned by golden tests in tests/; don't change logic here without updating them.
 */
#include "chartrules.h"
#include "apmlog.h"

#include <QDebug>
#include <QStringList>

namespace parsers {

/* from chartManager::dataIncome: value of one graph rule
 * A\+B sums, A\/B divides (sums first: A\+B\/C is (A+B)/C), A\|B is the first of the columns found
 * (in the json file the backslash is doubled);
 * an operand is a column or a number. Worked out in double; a value missing (-1) or a division by 0
 * gives -1, which the chart draws as a gap.
 */
double evaluateChartRule(const QString &graphrule, const QString &headersString, const QString &dataString)
{
    if (!graphrule.contains("\\/") && !graphrule.contains("\\+"))
        {
            return getValueByHeader(graphrule, headersString, dataString);
        }
    double result = 0;
    bool first = true;
    for (const QString &divPart : graphrule.split("\\/"))
        {
            double sum = 0;
            for (const QString &operand : divPart.split("\\+"))
                {
                    bool isNumber;
                    double value = operand.toDouble(&isNumber);
                    if (!isNumber)
                        {
                            value = getValueByHeader(operand, headersString, dataString);
                            if (value == -1)
                                {
                                    return -1;
                                }
                        }
                    sum += value;
                }
            if (first)
                {
                    result = sum;
                    first = false;
                }
            else if (sum == 0)
                {
                    return -1;
                }
            else
                {
                    result /= sum;
                }
        }
    return result;
}

/* from chartManager::getValueByHeader */
double getValueByHeader(QString header, QString headersString, QString dataString)
{
    QStringList headersStringList=headersString.split(",");
    QStringList dataStringList=dataString.split(",");
    if(header.contains("\\|"))
    {
        foreach (QString str, header.split("\\|"))
        {
            if(headersStringList.contains(str))
            {
                header=str;
                break;
            }
        }

    }
    if(headersStringList.count()==dataStringList.count())
    {
    for(int i=0;i<headersStringList.count();i++)
    {
        if(headersStringList[i]==header)
        {
            return dataStringList[i].toDouble();
        }
    }
    }
        else
    {
        qCDebug(lcChart).noquote()<<"rule"<<header<<": the header has"<<headersStringList.count()<<"columns, the row"<<dataStringList.count();
        return -1;}
        qCDebug(lcChart).noquote()<<"rule"<<header<<": no such column";
        return -1;
}

} // namespace parsers
