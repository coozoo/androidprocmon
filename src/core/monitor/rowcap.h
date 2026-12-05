/* Author: Yuriy Kuzin
 * The monitors' tables keep the last rows only: a day of samples would be millions of items
 * (the csv log keeps them all).
 */
#ifndef ROWCAP_H
#define ROWCAP_H

#include <QStandardItemModel>

namespace RowCap {

//as many as a chart keeps (chartRealTime::maxPoints)
const int maxRows = 20000;

//the oldest rows out until keep are left: the model keeps the rows as they came (the views sort
//a proxy, not the model), so they are the top ones
inline void trimOldest(QStandardItemModel *model, int keep = maxRows)
{
    if (model->rowCount() > keep)
        {
            model->removeRows(0, model->rowCount() - keep);
        }
}

} // namespace RowCap

#endif // ROWCAP_H
