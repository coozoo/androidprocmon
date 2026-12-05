/* Author: Yuriy Kuzin
 * sure it's based on example provided by qcustomplot
 * so it can contain some odd strings :)
 */
#include "chartrealtime.h"

#include <cmath>

namespace {
//a press and release this close is a click (freezes the values), farther is a drag (moves the view)
const int kClickDistance = 5;
}

chartRealTime::chartRealTime(QMainWindow *parent) : QMainWindow(parent)
{
    //create dock to place chart over it (the parent window owns it, and it the plot)
    chart_dockwidget=new QDockWidget(parent);
    parent->addDockWidget(Qt::RightDockWidgetArea, chart_dockwidget);

    //create chart object
    customPlot=new QCustomPlot(parent);
    customPlot->setMaximumSize(std::numeric_limits<int>::max(),std::numeric_limits<int>::max());

    // Add vertical cursor line and label
    cursorLine = new QCPItemStraightLine(customPlot);
    cursorLine->setPen(QPen(Qt::DashLine));
    cursorLine->point1->setCoords(0, 0);
    cursorLine->point2->setCoords(0, 1);
    cursorLine->setVisible(false);

    cursorLabel = new QCPItemText(customPlot);
    cursorLabel->setText("");
    cursorLabel->setVisible(false);
    cursorLabel->setPen(QPen(Qt::black));
    cursorLabel->setBrush(QBrush(QColor(255,255,200,200)));
    //the size of the axes' and the legend's text
    cursorLabel->setFont(QFont("Helvetica", 8));
    cursorLabel->setPadding(QMargins(4, 2, 4, 2));
    customPlot->addLayer("overlay", customPlot->layer("main"), QCustomPlot::limAbove);
    cursorLabel->setLayer("overlay");
    cursorLabel->setPositionAlignment(Qt::AlignLeft | Qt::AlignTop);
    cursorLabel->setTextAlignment(Qt::AlignLeft);

    chart_dockwidget->setFeatures(QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetFloatable);
    chart_dockwidget->setAllowedAreas(Qt::AllDockWidgetAreas);
    chart_dockwidget->setWidget(customPlot);

    //set init data of chart
    setupRealtimeDataDemo(customPlot);

    //connect visibility signal for replotting
    connect(chart_dockwidget, &QDockWidget::visibilityChanged, this, &chartRealTime::on_visibilityChanged);
    //connect when dock undocked
    connect(chart_dockwidget, &QDockWidget::topLevelChanged, this, &chartRealTime::on_dockLocationChanged);

    //the values under the cursor go after 10 s without moving
    tooltipHideTimer.setSingleShot(true);
    tooltipHideTimer.setInterval(10000);
    connect(&tooltipHideTimer, &QTimer::timeout, this, &chartRealTime::hideTooltipAndTracers);
    //at most about 10 replots a second
    replotTimer.setSingleShot(true);
    replotTimer.setInterval(100);
    connect(&replotTimer, &QTimer::timeout, customPlot, [this]() { customPlot->replot(); });

    //a click freezes the values, a drag moves the view, a double-click follows the data again
    connect(customPlot, &QCustomPlot::mousePress, this, [this](QMouseEvent *event)
    {
        pressPos = event->pos();
        pressed = true;
    });
    connect(customPlot, &QCustomPlot::mouseRelease, this, [this](QMouseEvent *event)
    {
        if (!pressed)
            {
                return;
            }
        pressed = false;
        if ((event->pos() - pressPos).manhattanLength() < kClickDistance)
            {
                frozen = !frozen;
                if (frozen)
                    {
                        tooltipHideTimer.stop();
                    }
                else
                    {
                        hideTooltipAndTracers();
                    }
            }
        else if (moveZoom)
            {
                following = false;
            }
    });
    connect(customPlot, &QCustomPlot::mouseWheel, this, [this]() { following = false; });
    customPlot->installEventFilter(this);
    connect(customPlot, &QCustomPlot::mouseDoubleClick, this, [this]()
    {
        frozen = false;
        fitView();
    });
}

chartRealTime::~chartRealTime()
{
}

bool chartRealTime::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == customPlot && event->type() == QEvent::Wheel)
        {
            if (!moveZoom)
                {
                    //ignored and not delivered to the plot: Qt passes it on to the parents
                    event->ignore();
                    return true;
                }
        }
    return QMainWindow::eventFilter(watched, event);
}

void chartRealTime::setMoveZoom(bool on)
{
    moveZoom = on;
    customPlot->setInteractions(on ? QCP::iRangeDrag | QCP::iRangeZoom : QCP::Interactions());
}

/* slot to emit signal when dock is undocked
 *
 */
void chartRealTime::on_dockLocationChanged(bool state)
{
    emit dockLocationChanged(state);
}

/* function to reset chart
 * every graph emptied, the view back to its first range
 */
void chartRealTime::reset()
{
    for (int i = 0; i < customPlot->graphCount(); ++i)
        {
            customPlot->graph(i)->data()->clear();
        }
    hideTooltipAndTracers();
    frozen = false;
    following = true;
    customPlot->yAxis->setRange(0, 30);
    const double now = QDateTime::currentMSecsSinceEpoch() / 1000.0;
    customPlot->xAxis->setRange(now, getRange(), Qt::AlignRight);
    requestReplot();
}

/* function to setup different init parameters */
void chartRealTime::setupRealtimeDataDemo(QCustomPlot *customPlot)
{
    customPlot->xAxis->setTickLabelFont(QFont("Helvetica", 7));
    customPlot->yAxis->setTickLabelFont(QFont("Helvetica", 7));
    customPlot->legend->setVisible(true);
    customPlot->legend->setFont(QFont("Helvetica", 7));
    customPlot->legend->setBrush(QColor(255, 255, 255, 150));

    //the clock: keys are seconds since 1970
    QSharedPointer<QCPAxisTickerDateTime> timeTicker(new QCPAxisTickerDateTime);
    timeTicker->setDateTimeFormat("hh:mm:ss");
    timeTicker->setDateTimeSpec(Qt::LocalTime);
    customPlot->xAxis->setTicker(timeTicker);
    customPlot->axisRect()->setupFullAxesBox();
    customPlot->yAxis->setRange(0, 30);
    customPlot->xAxis->setRange(QDateTime::currentMSecsSinceEpoch() / 1000.0, getRange(), Qt::AlignRight);

    //no drag to move, no wheel to zoom until setMoveZoom(true)
    customPlot->setInteractions(QCP::Interactions());

    // make left and bottom axes transfer their ranges to right and top axes:
    connect(customPlot->xAxis, qOverload<const QCPRange &>(&QCPAxis::rangeChanged), customPlot->xAxis2, qOverload<const QCPRange &>(&QCPAxis::setRange));
    connect(customPlot->yAxis, qOverload<const QCPRange &>(&QCPAxis::rangeChanged), customPlot->yAxis2, qOverload<const QCPRange &>(&QCPAxis::setRange));
    //nothing below zero: moving or zooming down stops there
    connect(customPlot->yAxis, qOverload<const QCPRange &>(&QCPAxis::rangeChanged), this, [customPlot](const QCPRange &newRange)
    {
        if (newRange.lower < 0)
            {
                customPlot->yAxis->setRange(0, newRange.size());
            }
    });

    //show lable for mouse position
    connect(customPlot, &QCustomPlot::mouseMove, this, &chartRealTime::showPointToolTip);
    // datacoming signal to the slot
    connect(this, &chartRealTime::datacoming, this, &chartRealTime::on_datacoming);
}

/* slot to set window title */
void chartRealTime::on_setChartTitle()
{
    chart_dockwidget->setWindowTitle(chartTitle());
    chart_dockwidget->setObjectName(chartTitle());
}
/* slot to add vertical lable */
void chartRealTime::setYAxisLabel(const QString &yAxisLabel)
{
    customPlot->yAxis->setLabel(yAxisLabel);
}

/* function to set plot title on top of plot
 * plotTitle - yes it's title of plot :)
 */
void chartRealTime::setPlotTitle(const QString &plotTitle)
{
    QFont font("Helvetica", 9);
    font.setBold(true);
    customPlot->plotLayout()->insertRow(0);
    customPlot->plotLayout()->addElement(0, 0, new QCPTextElement(customPlot, plotTitle,font));
}

void chartRealTime::requestReplot()
{
    if (customPlot->isVisible() && !replotTimer.isActive())
        {
            replotTimer.start();
        }
}

/* slot to add value onto plot
 * dateTime - when the values were measured, the point's place on the x axis
 * data - values list should match with graph values amount
 */
void chartRealTime::on_datacoming(const QDateTime &dateTime, const QList<double> &data)
{
    const double key = (dateTime.isValid() ? dateTime.toMSecsSinceEpoch() : QDateTime::currentMSecsSinceEpoch()) / 1000.0;
    double top = customPlot->yAxis->range().upper;
    for (int i = 0; i < data.size() && i < customPlot->graphCount(); ++i)
        {
            QCPGraph *graph = customPlot->graph(i);
            //below zero: the rule found nothing - a gap, not a dip
            const double value = data[i] < 0 ? std::numeric_limits<double>::quiet_NaN() : data[i];
            graph->addData(key, value);
            //the oldest go
            if (graph->data()->size() > maxPoints)
                {
                    graph->data()->removeBefore((graph->data()->constBegin() + (graph->data()->size() - maxPoints))->key);
                }
            if (!std::isnan(value) && value > top)
                {
                    top = value;
                }
        }
    if (following)
        {
            if (top > customPlot->yAxis->range().upper)
                {
                    //10% above the highest
                    customPlot->yAxis->setRange(0, top * 1.1);
                }
            followData(false);
        }
    requestReplot();
}

/* x window: the newest `range` seconds; without flow, once there is more than that, everything
 * squeezed in. shrinkY - the y range fitted to the data in the window, not only grown
 */
void chartRealTime::followData(bool shrinkY)
{
    double first = std::numeric_limits<double>::max();
    double last = std::numeric_limits<double>::lowest();
    for (int i = 0; i < customPlot->graphCount(); ++i)
        {
            const auto data = customPlot->graph(i)->data();
            if (!data->isEmpty())
                {
                    first = qMin(first, data->constBegin()->key);
                    last = qMax(last, (data->constEnd() - 1)->key);
                }
        }
    if (last < first)
        {
            return;
        }
    const int currentRange = getRange();
    if (!getisflow() && last - first >= currentRange)
        {
            customPlot->xAxis->setRange(first, last);
        }
    else
        {
            customPlot->xAxis->setRange(last, currentRange, Qt::AlignRight);
        }
    if (shrinkY)
        {
            double top = 0;
            const QCPRange window = customPlot->xAxis->range();
            for (int i = 0; i < customPlot->graphCount(); ++i)
                {
                    bool found = false;
                    const QCPRange values = customPlot->graph(i)->data()->valueRange(found, QCP::sdBoth, window);
                    if (found)
                        {
                            top = qMax(top, values.upper);
                        }
                }
            customPlot->yAxis->setRange(0, top > 0 ? top * 1.1 : 30);
        }
}

void chartRealTime::fitView()
{
    following = true;
    followData(true);
    requestReplot();
}

/* dataslot but really function to emit signal that data coming
 * dateTime - when the values were measured
 * data - values list should match with graph values amount
 */
void chartRealTime::dataSlot(const QDateTime &dateTime, const QList<double> &data)
{
    emit datacoming(dateTime,data);
}


/* Function to add graphs onto plot
 * graphs - name of lines
 *          if contains [ ] make it shaded at bottom
 */
void chartRealTime::addGraphs(const QStringList &graphs)
{
    int i=0;
    for (const QString &str : graphs)
        {
            customPlot->addGraph();
            customPlot->graph(i)->setLineStyle(QCPGraph::lsLine);
            const QColor color = uniColor[i % uniColor.count()];
            customPlot->graph(i)->setPen(QPen(color, 2));
            if(str.contains("[") && str.contains("]"))
                {
                    QColor shade = color;
                    shade.setAlpha(70);
                    customPlot->graph(i)->setBrush(QBrush(shade));
                }
            customPlot->graph(i)->setName(str);

            QCPItemTracer* tracer = new QCPItemTracer(customPlot);
            tracer->setStyle(QCPItemTracer::tsCircle);
            tracer->setPen(QPen(color, 2));
            tracer->setBrush(Qt::yellow);
            tracer->setSize(12);
            tracer->setVisible(false);
            tracer->setLayer("overlay");
            tracers.append(tracer);

            i++;
        }
}

/* replot if chart become visible */
void chartRealTime::on_visibilityChanged(bool)
{
    requestReplot();
}

QString chartRealTime::tooltipText() const
{
    return cursorLabel && cursorLabel->visible() ? cursorLabel->text() : QString();
}

/* the label's place: beside the point, inside the plot */
void chartRealTime::placeLabel(double key, double value)
{
    const QRect plotRect = customPlot->axisRect()->rect();
    const int pixelX = int(customPlot->xAxis->coordToPixel(key));
    const int pixelY = int(customPlot->yAxis->coordToPixel(std::isnan(value) ? customPlot->yAxis->range().center() : value));
    const QSize size = QFontMetrics(cursorLabel->font()).size(0, cursorLabel->text()) + QSize(12, 8);
    QPoint offset(-size.width() - 12, -size.height() - 12);
    if (pixelX + offset.x() < plotRect.left())
        {
            offset.setX(12);
        }
    if (pixelY + offset.y() < plotRect.top())
        {
            offset.setY(12);
        }
    cursorLabel->position->setCoords(customPlot->xAxis->pixelToCoord(pixelX + offset.x()),
                                     customPlot->yAxis->pixelToCoord(pixelY + offset.y()));
}

bool chartRealTime::showValuesAt(double key)
{
    QString labelText;
    double labelKey = std::numeric_limits<double>::quiet_NaN();
    double labelValue = std::numeric_limits<double>::quiet_NaN();
    for (int i = 0; i < customPlot->graphCount(); ++i)
        {
            QCPGraph *graph = customPlot->graph(i);
            QCPItemTracer *tracer = i < tracers.size() ? tracers[i] : nullptr;
            const QString name = graph->name().isEmpty() ? QString("Graph %1").arg(i + 1) : graph->name();
            const auto data = graph->data();
            if (data->isEmpty())
                {
                    if (tracer)
                        {
                            tracer->setVisible(false);
                        }
                    labelText += name + ": ---\n";
                    continue;
                }
            //the nearest point: binary search, then the neighbour if it is closer
            auto it = data->findBegin(key, false);
            if (it == data->constEnd())
                {
                    --it;
                }
            if (it != data->constBegin() && std::abs((it - 1)->key - key) < std::abs(it->key - key))
                {
                    --it;
                }
            if (std::isnan(labelKey))
                {
                    labelKey = it->key;
                    labelValue = it->value;
                }
            if (tracer)
                {
                    tracer->setGraph(graph);
                    tracer->setGraphKey(it->key);
                    tracer->setInterpolating(false);
                    tracer->setVisible(!std::isnan(it->value));
                }
            labelText += name + ": " + (std::isnan(it->value) ? QString("---") : QString::number(it->value, 'g', 6)) + "\n";
        }
    if (std::isnan(labelKey))
        {
            hideTooltipAndTracers();
            return false;
        }
    shownKey = labelKey;
    const QString time = QDateTime::fromMSecsSinceEpoch(qint64(std::llround(labelKey * 1000))).toString("yyyy-MM-dd hh:mm:ss.zzz");
    cursorLabel->setText(time + "\n" + labelText.trimmed());
    cursorLabel->setVisible(true);
    cursorLine->point1->setCoords(labelKey, 0);
    cursorLine->point2->setCoords(labelKey, 1);
    cursorLine->setVisible(true);
    placeLabel(labelKey, labelValue);
    tooltipHideTimer.start();
    customPlot->replot(QCustomPlot::rpQueuedReplot);
    return true;
}

/* show lable with current position over plot */
void chartRealTime::showPointToolTip(QMouseEvent *event)
{
    //frozen by a click, or the view being dragged
    if (frozen || (event->buttons() & Qt::LeftButton))
        {
            return;
        }
    const double previous = shownKey;
    if (showValuesAt(customPlot->xAxis->pixelToCoord(event->pos().x())) && shownKey != previous)
        {
            emit tracerTimeChanged(qint64(std::llround(shownKey * 1000)));
        }
}

void chartRealTime::showTracerAtTime(qint64 time)
{
    if (!frozen)
        {
            showValuesAt(time / 1000.0);
        }
}

void chartRealTime::hideTooltipAndTracers()
{
    cursorLabel->setVisible(false);
    cursorLine->setVisible(false);
    for (QCPItemTracer *tracer : std::as_const(tracers))
        {
            tracer->setVisible(false);
        }
    shownKey = std::numeric_limits<double>::quiet_NaN();
    customPlot->replot(QCustomPlot::rpQueuedReplot);
}

void chartRealTime::on_setRange()
{
    if (following)
        {
            followData(false);
            requestReplot();
        }
}

void chartRealTime::on_setisflow()
{
    if (following)
        {
            followData(false);
            requestReplot();
        }
}

/* function to save plot as images
 * imagePath - path where to save image (image name not included it's generated inside chart based on name of chart)
 * imageType - imagetype png,jpg (bmp, pdf not supported yet)
 * width - image width
 * height - image height
 */
void chartRealTime::saveImage(const QString &imagePath, const QString &imageType, int width, int height)
{
    //replace charachters which posibly incorrect for filename in chart name with underscore
    QString chartname=chart_dockwidget->windowTitle();
    static const QRegularExpression forbidden("[ <>:\"/\\\\|&*@#$%^+=`?]");
    chartname.replace(forbidden, "_");
    if(imageType.toLower()=="png")
    {
        customPlot->savePng(imagePath + chartname +".png",width,height,1.0,-1);
    }
    else if(imageType.toLower()=="jpg")
    {
        customPlot->saveJpg(imagePath + chartname+".jpg",width,height,1.0,-1);
    }
}
