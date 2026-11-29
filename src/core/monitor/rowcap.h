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

//the oldest rows (by the time in column 0, "yyyy-MM-dd hh:mm:ss.zzz" sorts as text) out until maxRows are left;
//the table may have been sorted by another column, so the oldest is looked for, not taken from the top
inline void trimOldest(QStandardItemModel *model, int keep = maxRows)
{
    while (model->rowCount() > keep)
        {
            int oldest = 0;
            QString first = model->index(0, 0).data().toString();
            for (int row = 1; row < model->rowCount(); ++row)
                {
                    const QString time = model->index(row, 0).data().toString();
                    if (time < first)
                        {
                            first = time;
                            oldest = row;
                        }
                }
            model->removeRow(oldest);
        }
}

} // namespace RowCap

#endif // ROWCAP_H
