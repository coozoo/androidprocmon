/* Author: Yuriy Kuzin
 * Process list: one run of top, every process into the model.
 */
#ifndef PROCESSLIST_H
#define PROCESSLIST_H

#include <QObject>
#include <QStandardItemModel>
#include "adbclient.h"
#include "devicesession.h"

class ProcessList : public QObject
{
    Q_OBJECT
public:
    ProcessList(AdbClient *adbClient, const DeviceSession *deviceSession, QObject *parent = nullptr);

    QStandardItemModel *model() const { return processList_model; }

    //empty the model and fill it from top again
    void refresh();
    void clear();

    /* function to get header id by name from process list table
     * columnName - case insensetive, part of the name is enough
     * return: id of column or -1 if not found
     */
    int headerIdByName(const QString &columnName) const;

private:
    AdbClient *adb;
    const DeviceSession *session;
    QStandardItemModel *processList_model;
};

#endif // PROCESSLIST_H
