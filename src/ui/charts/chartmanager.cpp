/* Author: Yuriy Kuzin
 */
#include "chartmanager.h"
#include "apmlog.h"
#include "chartrules.h"
#include "timestamp.h"
#include <QFrame>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>

chartManager::chartManager(QWidget *parent) : QWidget(parent)
{
    main_gridlayout=new QGridLayout();
    parent->setLayout(main_gridlayout);
    //connect if property for json rules changed
    connect(this, &chartManager::jsonChartRuleObjectChanged, this, &chartManager::on_jsonChartRuleObjectChanged);
}

chartManager::~chartManager()
{
    //the charts' windows are children of this widget: deleted with it
}

/* slot called when setting graph rules property
 * the charts of earlier rules are replaced: ranges, flow, zoom and tracers are set again by the caller
 */
void chartManager::on_jsonChartRuleObjectChanged()
{
    //the places of the old charts (each holds its chart's window) go with their charts
    while (QLayoutItem *item = main_gridlayout->takeAt(0))
    {
        delete item->widget();
        delete item;
    }
    listCharts.clear();
    chartRules.clear();
    QJsonDocument jsonRuleDoc=QJsonDocument::fromJson(getjsonChartRuleObject().toUtf8());
    QJsonObject jsonRuleObj=jsonRuleDoc.object();
    QJsonArray jsonRuleArr=jsonRuleObj["charts"].toArray();
    int i=0;
    int startrow=0;
    int numberinrow=2;
    //add charts
    for (const QJsonValue &chartItem : jsonRuleArr)
    {
        //the chart's place in the grid: the chart, or a note while it is in a window of its own
        QStackedWidget *chart_place=new QStackedWidget(this);
        chart_place->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
        //place each chart into mainwindow
        //made without a parent: a QMainWindow is a window of its own until it is reparented,
        //and addWidget reparents only a widget that has another parent
        QMainWindow *chart_mainwindow=new QMainWindow();
        chart_mainwindow->setAnimated(true);
        chart_mainwindow->setDockNestingEnabled(true);
        chart_place->addWidget(chart_mainwindow);
        chartRealTime *chart=new chartRealTime(chart_mainwindow);
        chart->setParent(chart_mainwindow);
        chart->setRange(600);
        //place all charts into grid
        if(i<numberinrow)
        {
            main_gridlayout->addWidget(chart_place,startrow,i);
        }
        else
        {
            if(i%numberinrow==0)
            {startrow++;}
            main_gridlayout->addWidget(chart_place,startrow,i%numberinrow);
        }
        chart_mainwindow->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);

        chart_mainwindow->setMinimumHeight(200);
        chart_mainwindow->setMinimumWidth(150);

        //set chart parameters from json
        chart->setChartTitle(chartItem.toObject()["chart"].toString());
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
        QStringList rules;
        QJsonArray jsonGraphsArr=chartItem.toObject()["graphs"].toArray();
        for (const QJsonValue &graphItem : jsonGraphsArr)
        {
            graphs.append(graphItem.toObject()["name"].toString());
            rules.append(graphItem.toObject()["rule"].toString());
        }
        chart->addGraphs(graphs);

        //shown in the chart's place while it is undocked, with a way back
        QFrame *placeholder=new QFrame();
        placeholder->setFrameShape(QFrame::StyledPanel);
        QVBoxLayout *placeholder_layout=new QVBoxLayout(placeholder);
        QLabel *placeholder_label=new QLabel(tr("\"%1\" is in a window of its own").arg(chart->chartTitle()));
        placeholder_label->setAlignment(Qt::AlignCenter);
        placeholder_label->setWordWrap(true);
        placeholder_label->setForegroundRole(QPalette::PlaceholderText);
        QPushButton *dockback_button=new QPushButton(tr("Put it back"));
        dockback_button->setToolTip(tr("Return the chart to its place (or double-click the title of its window)"));
        connect(dockback_button, &QPushButton::clicked, chart, [chart]() { chart->chart_dockwidget->setFloating(false); });
        placeholder_layout->addStretch();
        placeholder_layout->addWidget(placeholder_label);
        placeholder_layout->addWidget(dockback_button, 0, Qt::AlignHCenter);
        placeholder_layout->addStretch();
        chart_place->addWidget(placeholder);
        //undocked: the note; docked again: the chart
        connect(chart, &chartRealTime::dockLocationChanged, chart_place, [chart_place, placeholder, chart_mainwindow](bool floating)
        {
            chart_place->setCurrentWidget(floating ? static_cast<QWidget*>(placeholder) : chart_mainwindow);
        });

        listCharts.append(chart);
        chartRules.append(rules);
        i++;
    }
}

/* slot on data come
 * headersString - list of headers
 * dataString - values for Process
 * headersString and dataString elements count should be identical
 */
void chartManager::dataIncome(QString headersString, QString dataString)
{
    //the rules were read when they were set (this parsed the json for every row); the time once for the row
    const QDateTime time = parseTime(dataString.section(',', 0, 0));
    for (int i = 0; i < listCharts.count(); i++)
        {
            QList<double> dataset;
            for (const QString &graphrule : std::as_const(chartRules[i]))
                {
                    dataset.append(parsers::evaluateChartRule(graphrule, headersString, dataString));
                }
            listCharts[i]->dataSlot(time, dataset);
        }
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
    qCDebug(lcChart)<<"setAllRanges"<<range;
    for(int i=0;i<listCharts.count();i++)
    {
       chartRealTime *chart=listCharts.at(i);
       chart->setRange(range);
    }
}

void chartManager::setisflow(bool flow)
{
    qCDebug(lcChart)<<"setisflow"<<flow;
    for(int i=0;i<listCharts.count();i++)
    {
       chartRealTime *chart=listCharts.at(i);
       chart->setisflow(flow);
    }
}

void chartManager::setMoveZoom(bool on)
{
    qCDebug(lcChart)<<"setMoveZoom"<<on;
    for (chartRealTime *chart : std::as_const(listCharts))
        {
            chart->setMoveZoom(on);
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
    qCDebug(lcChart)<<"saveAllCharts"<<imagePath<<imageType<<width<<height;
    for(int i=0;i<listCharts.count();i++)
    {
       chartRealTime *chart=listCharts.at(i);
       chart->saveImage(imagePath,imageType,width,height);
    }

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
    return Timestamp::parse(time);
}
