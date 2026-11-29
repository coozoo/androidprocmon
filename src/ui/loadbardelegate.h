/* Author: Yuriy Kuzin
 * A percent as a bar behind its number: green, yellow from 60%, red from 85%.
 */
#ifndef LOADBARDELEGATE_H
#define LOADBARDELEGATE_H

#include <QPainter>
#include <QStyledItemDelegate>

class LoadBarDelegate : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        bool ok = false;
        const double load = index.data().toDouble(&ok);
        if (ok && !index.data().toString().isEmpty())
            {
                const QColor color = load >= 85 ? QColor(230, 90, 80) : (load >= 60 ? QColor(235, 190, 60) : QColor(110, 190, 100));
                QRect bar = option.rect.adjusted(1, 2, -1, -2);
                bar.setWidth(int(bar.width() * qBound(0.0, load, 100.0) / 100.0));
                painter->fillRect(bar, color);
            }
        QStyledItemDelegate::paint(painter, option, index);
    }
};

#endif // LOADBARDELEGATE_H
