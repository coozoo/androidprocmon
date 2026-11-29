/* Author: Yuriy Kuzin
 * Process list: top run once (Refresh) or again and again (auto-update), the processes into the model.
 */
#ifndef PROCESSLIST_H
#define PROCESSLIST_H

#include <QObject>
#include <QProcess>
#include <QStandardItemModel>
#include "adbclient.h"
#include "devicesession.h"

class ProcessList : public QObject
{
    Q_OBJECT
public:
    ProcessList(AdbClient *adbClient, const DeviceSession *deviceSession, QObject *parent = nullptr);
    ~ProcessList();

    QStandardItemModel *model() const { return processList_model; }

    //top once (without blocking), its processes merged into the model: updated() tells when
    void refresh();
    void clear();

    /* auto-update: one adb shell runs top once, a marker line, a pause - again and again
     * (a top of its own each round: toybox 0.7 in batch mode repeats its first frame forever)
     * every frame is merged into the model; seconds - the pause
     */
    void startStreaming(int seconds);
    void stopStreaming();
    bool isStreaming() const { return stream->state() != QProcess::NotRunning; }
    //a device is chosen (the list of devices is empty while it is read again)
    bool hasDevice() const { return !session->serial.isEmpty(); }

    /* the processes of fresh into model, rows kept by PID: changed cells set, new processes
     * appended, ended ones removed - the table keeps its selection, scroll and sort.
     * Other columns (or no PID column): model becomes a copy of fresh.
     * return: the columns changed
     */
    static bool merge(QStandardItemModel *model, const QStandardItemModel &fresh);

    //what auto-update runs in the device's shell (for tests)
    QString streamCommand(int seconds) const;
    static QString frameMarker() { return QStringLiteral("__APM_FRAME__"); }

    /* function to get header id by name from process list table
     * columnName - case insensetive, part of the name is enough
     * return: id of column or -1 if not found
     */
    int headerIdByName(const QString &columnName) const;

signals:
    //the model got new data; columnsChanged - other columns than before (widths to fit again)
    void updated(bool columnsChanged);
    //auto-update ended without being stopped: why (adb's or top's words)
    void streamStopped(const QString &why);

private:
    //top -n 1 for this device's top, without "-s serial shell"
    QString topOnce() const;
    //parsed and merged; return: it had processes
    bool applyFrame(const QString &text);

    AdbClient *adb;
    const DeviceSession *session;
    QStandardItemModel *processList_model;
    QProcess *stream;
    QString streamBuffer;
    bool stopping = false;
    //a Refresh is running
    bool refreshing = false;
};

#endif // PROCESSLIST_H
