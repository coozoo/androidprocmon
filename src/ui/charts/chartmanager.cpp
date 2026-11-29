/* Author: Yuriy Kuzin
 */
#include "chartmanager.h"
#include "chartrules.h"

chartManager::chartManager(QWidget *parent) : QWidget(parent)
{
    main_gridlayout=new QGridLayout();
    parent->setLayout(main_gridlayout);
    // just example that will be used here a lot
    // no loop here because no charts yet :)
    for(int i=0;i<listCharts.count();i++)
    {
       chartRealTime *chart=listCharts.at(i);
        qDebug()<<chart;
    }
    //connect if property for json rules changed
    connect(this, &chartManager::jsonChartRuleObjectChanged, this, &chartManager::on_jsonChartRuleObjectChanged);
}

chartManager::~chartManager()
{
    //the charts' windows are children of this widget: deleted with it
}

/* slot called when setting graph rules property
 * currently works only on adding graphs so no deletion
 * if you want change amount of graph by changing json
 * then you need to recreate object
 */
void chartManager::on_jsonChartRuleObjectChanged()
{
    QJsonDocument jsonRuleDoc=QJsonDocument::fromJson(getjsonChartRuleObject().toUtf8());
    QJsonObject jsonRuleObj=jsonRuleDoc.object();
    QJsonArray jsonRuleArr=jsonRuleObj["charts"].toArray();
    qDebug()<<jsonRuleArr;
    int i=0;
    int startrow=0;
    int numberinrow=2;
    //add charts
    for (const QJsonValue &chartItem : jsonRuleArr)
    {
        qDebug()<<"chartItem"<<chartItem;
        //place each chart into mainwindow
        QMainWindow *chart_mainwindow=new QMainWindow(this);
        chart_mainwindow->installEventFilter(this);
        chart_mainwindow->setAnimated(true);
        chart_mainwindow->setDockNestingEnabled(true);
        chartRealTime *chart=new chartRealTime(chart_mainwindow);
        chart->setParent(chart_mainwindow);
        chart->setRange(600);
        //when chart is undocked then hide mainwindow
        connect(chart, &chartRealTime::dockLocationChanged, chart_mainwindow, &QMainWindow::setHidden);
        //place all charts into grid
        if(i<numberinrow)
        {
            main_gridlayout->addWidget(chart_mainwindow,startrow,i);
        }
        else
        {
            if(i%numberinrow==0)
            {startrow++;}
            main_gridlayout->addWidget(chart_mainwindow,startrow,i%numberinrow);
        }
        chart_mainwindow->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);

        chart_mainwindow->setMinimumHeight(200);
        chart_mainwindow->setMinimumWidth(150);

        //set chart parameters from json
        chart->setWindowTitle(chartItem.toObject()["chart"].toString());
        if(!chartItem.toObject()["vaxislabel"].isNull() && chartItem.toObject()["vaxislabel"].isString() && chartItem.toObject()["vaxislabel"].toString()!="")
        {
            chart->setYAxisLabel(chartItem.toObject()["vaxislabel"].toString());
        }
        if(!chartItem.toObject()["legend"].isNull() && chartItem.toObject()["legend"].isString() && chartItem.toObject()["legend"].toString()!="")
        {
            chart->setPlotTitle(chartItem.toObject()["legend"].toString());
        }
//        if(!chartItem.toObject()["description"].isNull() && chartItem.toObject()["description"].isString() && chartItem.toObject()["description"].toString()!="")
//        {
//            chart->setToolTip(chartItem.toObject()["description"].toString());
//        }

        // add graphs (lines) to chart
        QStringList graphs=QStringList();
        QJsonArray jsonGraphsArr=chartItem.toObject()["graphs"].toArray();
        for (const QJsonValue &graphItem : jsonGraphsArr)
        {
            qDebug()<<"graphItem"<<graphItem;
            graphs.append(graphItem.toObject()["name"].toString());
        }
        chart->addGraphs(graphs);
        listCharts.append(chart);
        i++;
    }

    //just for debug
    for(int i=0;i<listCharts.count();i++)
    {
       chartRealTime *chart=listCharts.at(i);
        qDebug()<<chart->getWindowTitle();
    }

}

/* slot on data come
 * headersString - list of headers
 * dataString - values for Process
 * headersString and dataString elements count should be identical
 */
void chartManager::dataIncome(QString headersString, QString dataString)
{

    QJsonDocument jsonRuleDoc=QJsonDocument::fromJson(getjsonChartRuleObject().toUtf8());
    QJsonObject jsonRuleObj=jsonRuleDoc.object();
    QJsonArray jsonRuleArr=jsonRuleObj["charts"].toArray();
    // very stupid attempt to sum and multiply items
    // it works on simple conditions but it really should be changed
    for (const QJsonValue &chartItem : jsonRuleArr)
    {
        qDebug()<<"chartItem"<<chartItem;
        //chartItem.toObject()["chart"].toString()
        QStringList graphs=QStringList();
        QJsonArray jsonGraphsArr=chartItem.toObject()["graphs"].toArray();
        QList<double> dataset;
        for (const QJsonValue &graphItem : jsonGraphsArr)
        {
            qDebug()<<"graphItem"<<graphItem;
            QString graphrule=graphItem.toObject()["rule"].toString();
            dataset.append(parsers::evaluateChartRule(graphrule,headersString,dataString));
        }
        for(int i=0;i<listCharts.count();i++)
        {
                  chartRealTime *chart=listCharts.at(i);
                  if(chart->getWindowTitle()==chartItem.toObject()["chart"].toString())
                  {
                    chart->dataSlot(parseTime(dataString.split(",")[0]), dataset);
                  }
        }

    }
}

/* Function to get value from commaseparated strings by header from another string
 * header - name of header
 * headersString - string with commaseparated headers
 * dataString - string with commaseparated values
 * return: id  (-1 if not found)
 */
double chartManager::getValueByHeader(QString header, QString headersString, QString dataString)
{
    return parsers::getValueByHeader(header, headersString, dataString);
}

/* function to reset all charts
 * it simply call reset functio for each chart
 */
void chartManager::resetAllCharts()
{
    for(int i=0;i<listCharts.count();i++)
    {
       chartRealTime *chart=listCharts.at(i);
       chart->reset();
    }
}

/* function set range of all charts
 * it simply call set range function for each chart
 */
void chartManager::setAllRanges(int range)
{
    qDebug()<<"setAllRanges"<<range;
    for(int i=0;i<listCharts.count();i++)
    {
       chartRealTime *chart=listCharts.at(i);
       chart->setRange(range);
    }
}

void chartManager::setisflow(bool flow)
{
    qDebug()<<"setisflow"<<flow;
    for(int i=0;i<listCharts.count();i++)
    {
       chartRealTime *chart=listCharts.at(i);
       chart->setisflow(flow);
    }
}

/* function to save all charts as images
 * imagePath - path where to save image (image name not included it's generated inside chart based on name of chart)
 * imageType - imagetype png,jpg (bmp, pdf not supported yet)
 * width - image width
 * height - image height
 */
void chartManager::saveAllCharts(QString imagePath, QString imageType, int width, int height)
{
    qDebug()<<"saveAllCharts"<<imagePath<<imageType<<width<<height;
    for(int i=0;i<listCharts.count();i++)
    {
       chartRealTime *chart=listCharts.at(i);
       chart->saveImage(imagePath,imageType,width,height);
    }

}

bool chartManager::eventFilter(QObject* obj, QEvent *event)
{
    Q_UNUSED(obj)
    if (event->type() == QEvent::MouseMove)
      {
        QMouseEvent *mouseEvent = static_cast<QMouseEvent*>(event);
        qDebug()<<QString("Chart main window mouse move (%1,%2)").arg(mouseEvent->pos().x()).arg(mouseEvent->pos().y());
      }
      return false;
}


/* the values shown on one chart are shown at the same time on the others
 * (by time: the charts can hold different points, an index would not match)
 */
void chartManager::connectTracers()
{
    for (int i = 0; i < listCharts.count(); ++i) {
        for (int j = 0; j < listCharts.count(); ++j) {
            if (i != j) {
                connect(listCharts[i], &chartRealTime::tracerTimeChanged, listCharts[j], &chartRealTime::showTracerAtTime);
            }
        }
    }
}

void chartManager::fitAllCharts()
{
    for (chartRealTime *chart : std::as_const(listCharts))
        {
            chart->fitView();
        }
}

QDateTime chartManager::parseTime(const QString &time)
{
    //ISO with milliseconds ("2026-11-29T05:20:01.123"), or the older "29/11/2026_05:20:01"
    QDateTime parsed = QDateTime::fromString(time, Qt::ISODateWithMs);
    if (!parsed.isValid())
        {
            parsed = QDateTime::fromString(time, "dd/MM/yyyy_hh:mm:ss");
        }
    return parsed;
}

