/* Author: Yuriy Kuzin
 * Chart rule math, moved verbatim out of chartManager.
 * Behaviour is pinned by golden tests in tests/; don't change logic here without updating them.
 */
#include "chartrules.h"
#include "apmlog.h"

#include <QDebug>
#include <QStringList>

namespace parsers {

/* from chartManager::dataIncome: value of one graph rule */
double evaluateChartRule(const QString &graphrule, const QString &headersString, const QString &dataString)
{
            if(graphrule.contains("\\/") || graphrule.contains("\\+"))
            {
                int calcresult=0;
                if(graphrule.contains("\\/"))
                {
                QStringList divPartsList=graphrule.split("\\/");
                 foreach (QString divstr, divPartsList)
                {
                    bool ok;
                    int divel = divstr.toInt(&ok);
                    if (ok)
                    {
                        if(calcresult!=0)
                        {
                            calcresult=calcresult/divel;
                        }
                        else
                        {
                            calcresult=divel;
                        }
                    }
                    else
                    {
                        int sumresult=0;
                        if(divstr.contains("\\+"))
                        {
                            QStringList sumPartsList=graphrule.split("\\+");
                            foreach (QString sumstr, sumPartsList)
                            {
                                bool ok;
                                int sumel = sumstr.toInt(&ok);
                                if (ok)
                                {
                                    sumresult=sumresult+sumel;
                                }
                                else
                                {
                                    sumresult=sumresult+getValueByHeader(sumstr,headersString,dataString);
                                }
                            }

                        }
                        else
                        {
                            if(calcresult!=0)
                            {
                            calcresult=calcresult/getValueByHeader(divstr,headersString,dataString);
                            }
                            else
                            {
                                calcresult=getValueByHeader(divstr,headersString,dataString);
                            }
                        }
                    }


                }
                }
                else if(!graphrule.contains("\\/") && graphrule.contains("\\+"))
                {
                    QStringList sumPartsList=graphrule.split("\\+");
                    foreach (QString sumstr, sumPartsList)
                    {
                        bool ok;
                        int sumel = sumstr.toInt(&ok);
                        if (ok)
                        {
                            calcresult=calcresult+sumel;
                        }
                        else
                        {
                            calcresult=calcresult+getValueByHeader(sumstr,headersString,dataString);
                        }
                    }
                }

                return (calcresult);
            }

            else
            {
                return (getValueByHeader(graphrule,headersString,dataString));
            }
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
