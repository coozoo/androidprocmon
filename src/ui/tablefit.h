/* Author: Yuriy Kuzin
 * Column widths of a table whose values change every round: fitted once, then only widened when a
 * value no longer fits (fitting every round made the columns jump with the numbers).
 */
#ifndef TABLEFIT_H
#define TABLEFIT_H

#include <QHeaderView>
#include <QTableView>

namespace TableFit {

inline void widenToFit(QTableView *table)
{
    for (int column = 0; column < table->model()->columnCount(); ++column)
        {
            //public in QAbstractItemView (QTableView's override is protected): the same virtual
            const QAbstractItemView *view = table;
            const int needed = qMax(view->sizeHintForColumn(column), table->horizontalHeader()->sectionSizeHint(column));
            if (needed > table->columnWidth(column))
                {
                    table->setColumnWidth(column, needed);
                }
        }
}

} // namespace TableFit

#endif // TABLEFIT_H
