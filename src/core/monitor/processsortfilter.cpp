/* Author: Yuriy Kuzin
 */
#include "processsortfilter.h"

ProcessSortFilter::ProcessSortFilter(QObject *parent) : QSortFilterProxyModel(parent)
{
    setFilterCaseSensitivity(Qt::CaseInsensitive);
    setFilterKeyColumn(-1);
    //the order is set by applySort, not again on each change of the model
    setDynamicSortFilter(false);
}

bool ProcessSortFilter::toNumber(const QString &text, double *value)
{
    QString number = text.trimmed();
    double scale = 1;
    if (number.endsWith('%'))
        {
            number.chop(1);
        }
    else if (!number.isEmpty())
        {
            switch (number.back().toUpper().unicode())
                {
                case 'K': scale = 1024.0; break;
                case 'M': scale = 1024.0 * 1024; break;
                case 'G': scale = 1024.0 * 1024 * 1024; break;
                case 'T': scale = 1024.0 * 1024 * 1024 * 1024; break;
                default: break;
                }
            if (scale != 1)
                {
                    number.chop(1);
                }
        }
    bool ok = false;
    const double parsed = number.toDouble(&ok);
    if (ok)
        {
            *value = parsed * scale;
        }
    return ok;
}

int ProcessSortFilter::compareValues(const QString &left, const QString &right)
{
    double a = 0;
    double b = 0;
    const bool leftNumber = toNumber(left, &a);
    const bool rightNumber = toNumber(right, &b);
    if (leftNumber && rightNumber)
        {
            return a < b ? -1 : (a > b ? 1 : 0);
        }
    if (leftNumber != rightNumber)
        {
            return leftNumber ? -1 : 1;
        }
    return QString::compare(left, right, Qt::CaseInsensitive);
}

void ProcessSortFilter::setSortKeys(const QList<SortKey> &sortKeys)
{
    keys = sortKeys;
    applySort();
}

void ProcessSortFilter::headerClicked(int column, bool adding)
{
    const QString name = headerName(column);
    if (name.isEmpty())
        {
            return;
        }
    int at = -1;
    for (int i = 0; i < keys.size(); ++i)
        {
            if (keys[i].column == name)
                {
                    at = i;
                }
        }
    if (!adding)
        {
            const bool again = keys.size() == 1 && at == 0;
            const Qt::SortOrder order = again && keys[0].order == Qt::AscendingOrder ? Qt::DescendingOrder : Qt::AscendingOrder;
            keys = {SortKey{name, order}};
        }
    else if (at < 0)
        {
            keys.append(SortKey{name, Qt::AscendingOrder});
        }
    else if (keys[at].order == Qt::AscendingOrder)
        {
            keys[at].order = Qt::DescendingOrder;
        }
    else
        {
            keys.removeAt(at);
        }
    applySort();
}

void ProcessSortFilter::applySort()
{
    keyColumns.clear();
    for (const SortKey &key : std::as_const(keys))
        {
            keyColumns.append(columnByName(key.column));
        }
    //lessThan applies each key's order itself: the sort is always "ascending";
    //unsorted (-1) is the model's own order
    invalidate();
    sort(primaryColumn(), Qt::AscendingOrder);
    //the sort indicator's header; no columns yet (an empty list): no section to tell about
    if (columnCount() > 0)
        {
            emit headerDataChanged(Qt::Horizontal, 0, columnCount() - 1);
        }
}

void ProcessSortFilter::setFilterText(const QString &text)
{
    setFilterFixedString(text);
    applySort();
}

int ProcessSortFilter::primaryColumn() const
{
    for (int column : keyColumns)
        {
            if (column >= 0)
                {
                    return column;
                }
        }
    return -1;
}

Qt::SortOrder ProcessSortFilter::primaryOrder() const
{
    for (int i = 0; i < keyColumns.size(); ++i)
        {
            if (keyColumns[i] >= 0)
                {
                    return keys[i].order;
                }
        }
    return Qt::AscendingOrder;
}

QVariant ProcessSortFilter::headerData(int section, Qt::Orientation orientation, int role) const
{
    //rows numbered as shown, not as they came from top
    if (orientation == Qt::Vertical && role == Qt::DisplayRole)
        {
            return section + 1;
        }
    const QVariant data = QSortFilterProxyModel::headerData(section, orientation, role);
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole || keys.size() < 2)
        {
            return data;
        }
    //more than one column sorts: each tells its place and way ("CPU% 1▼")
    const int at = keyColumns.indexOf(section);
    if (at < 0)
        {
            return data;
        }
    const QString arrow = keys[at].order == Qt::AscendingOrder ? QStringLiteral("▲") : QStringLiteral("▼");
    return QString("%1 %2%3").arg(data.toString()).arg(at + 1).arg(arrow);
}

bool ProcessSortFilter::lessThan(const QModelIndex &left, const QModelIndex &right) const
{
    const QAbstractItemModel *model = sourceModel();
    for (int i = 0; i < keys.size(); ++i)
        {
            const int column = keyColumns.value(i, -1);
            if (column < 0)
                {
                    continue;
                }
            const int result = compareValues(model->index(left.row(), column).data().toString(),
                                             model->index(right.row(), column).data().toString());
            if (result != 0)
                {
                    return keys[i].order == Qt::AscendingOrder ? result < 0 : result > 0;
                }
        }
    //ties keep the model's order
    return left.row() < right.row();
}

int ProcessSortFilter::columnByName(const QString &name) const
{
    if (!sourceModel())
        {
            return -1;
        }
    for (int column = 0; column < sourceModel()->columnCount(); ++column)
        {
            if (headerName(column) == name)
                {
                    return column;
                }
        }
    return -1;
}

QString ProcessSortFilter::headerName(int column) const
{
    return sourceModel() ? sourceModel()->headerData(column, Qt::Horizontal).toString() : QString();
}
