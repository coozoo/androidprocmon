/* Author: Yuriy Kuzin
 * sure it's based on example provided by qcustomplot
 */
#ifndef CHARTREALTIME_H
#define CHARTREALTIME_H

#include <QObject>
#include <QWidget>
#include <QTimer>
#include <QDockWidget>
#include <QColor>
#include <limits>
#include "qcustomplot.h"

/* One chart (in a dock of its own) with lines that grow as data comes.
 *
 * The x axis is the clock: each point at the time it was measured (the data's timestamp).
 * Values below zero mean "not found" in the chart rules: shown as a gap, the y axis never goes
 * below zero. A graph keeps at most maxPoints points (the oldest go).
 * Mouse: the values under the cursor (hidden after 10 s), a click freezes them (another click
 * lets go). With moveZoom on, dragging moves the view and the wheel zooms - then the chart stops
 * following new data until a double-click (or fitView()) brings it back; off (the default), the
 * view stays and the wheel scrolls the page the chart is on.
 */
class chartRealTime : public QMainWindow
{
    Q_OBJECT
    //window(dock) title
    //the chart's own title (QWidget's windowTitle is another thing: this hid it)
    Q_PROPERTY(QString chartTitle
           READ chartTitle
           WRITE setChartTitle
        )
    //range how much data range on chart
    Q_PROPERTY(int range
           READ getRange
           WRITE setRange
        )
    //range how much data range on chart
    Q_PROPERTY(bool isflow
           READ getisflow
           WRITE setisflow
        )
public:
    explicit chartRealTime(QMainWindow *parent = nullptr);
    ~chartRealTime();

    //points a graph keeps (about 11 hours at one point every 2 seconds)
    static const int maxPoints = 20000;

    void setupRealtimeDataDemo(QCustomPlot *customPlot);
    QCustomPlot *customPlot;
    QDockWidget *chart_dockwidget;
    //dateTime - when the values were measured (now, when invalid)
    void dataSlot(const QDateTime &dateTime, const QList<double> &data);
    void addGraphs(const QStringList &graphs);
    void setYAxisLabel(const QString &yAxisLabel);
    void setPlotTitle(const QString &plotTitle);
    void saveImage(const QString &imagePath, const QString &imageType, int width, int height);

    //the view follows new data (false after the user moved or zoomed it)
    bool isFollowing() const { return following; }
    //the values under the cursor are frozen by a click
    bool isFrozen() const { return frozen; }
    //the text of the values shown (empty when hidden)
    QString tooltipText() const;

    //list of colors to use by graphs tried to select unique
    QList<QColor> uniColor={ QColor(40,110,255),  QColor(0,183,48),    QColor(255,0,0),
                          QColor(0,128,64),    QColor(255,200,20),  QColor(0,155,175),
                          QColor(145,0,140),   QColor(205,125,0),   QColor(0,0,0)};

    void setChartTitle(const QString &title)
    {
        m_chartTitle = title;
        emit on_setChartTitle();
    }
    QString chartTitle() const
    { return m_chartTitle; }

    void setRange(int m_range)
    {
        range = m_range;
        emit on_setRange();
    }
    int getRange() const
    { return range; }

    void setisflow(bool m_isflow)
    {
        isflow = m_isflow;
        emit on_setisflow();
    }
    bool getisflow() const
    { return isflow; }

    void setMoveZoom(bool on);
    bool getMoveZoom() const
    { return moveZoom; }

protected:
    //the wheel over the plot when it does not zoom: left to the scroll area under the chart
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
  QString m_chartTitle;
  int range = 600;
  bool isflow = false;
  bool moveZoom = false;

  QCPItemStraightLine *cursorLine = nullptr;
  QCPItemText *cursorLabel = nullptr;
  QList<QCPItemTracer*> tracers;

  //key (seconds since 1970) of the point the values are shown for; NaN when none
  double shownKey = std::numeric_limits<double>::quiet_NaN();
  bool frozen = false;
  bool following = true;
  QPoint pressPos;
  bool pressed = false;
  QTimer tooltipHideTimer;
  //replots coalesced: data can come faster than it is worth drawing
  QTimer replotTimer;

  void requestReplot();
  //the x window and the y range from the data (following the newest)
  void followData(bool shrinkY);
  //tracers and the label at the point nearest to key on each graph; return: a point was found
  bool showValuesAt(double key);
  void placeLabel(double key, double value);

signals:
  void datacoming(QDateTime dateTime, QList<double> data);
  void dockLocationChanged(bool state);
  //the values shown moved to another point: time in ms since 1970 (other charts follow)
  void tracerTimeChanged(qint64 time);

public slots:
  //every graph emptied, the view back to following
  void reset();
  //the view on all data again, following new data
  void fitView();
  //the values at the point nearest to time (ms since 1970), as another chart shows them
  void showTracerAtTime(qint64 time);
  void hideTooltipAndTracers();

private slots:
  void on_setChartTitle();
  void on_datacoming(const QDateTime &dateTime, const QList<double> &data);
  void on_visibilityChanged(bool);
  void showPointToolTip(QMouseEvent *event);
  void on_dockLocationChanged(bool state);
  void on_setRange();
  void on_setisflow();
};

#endif // CHARTREALTIME_H
