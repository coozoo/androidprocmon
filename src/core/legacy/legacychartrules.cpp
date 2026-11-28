/* Author: Yuriy Kuzin
 * Legacy parsers moved verbatim out of chartManager (phase 0 of the refactor).
 * Behaviour is pinned by golden tests in tests/; don't change logic here without updating them.
 */
#include "legacychartrules.h"

#include <QDebug>
#include <QStringList>

namespace legacy {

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
    qDebug()<<"IIIIIIIIIIIIIIIIIIIIIII";
    qDebug()<<header;
    qDebug()<<headersStringList;
    qDebug()<<dataStringList;
    qDebug()<<headersStringList.count()<<"  "<<dataStringList.count();
    qDebug()<<"IIIIIIIIIIIIIIIIIIIIIII";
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
        qDebug()<<"impossible to find: length does not matched";
        return -1;}
        qDebug()<<"not Found";
        return -1;
}

} // namespace legacy
