/* Author: Yuriy Kuzin
 * Process list as shown: sorted by one or more columns, filtered by a text.
 */
#ifndef PROCESSSORTFILTER_H
#define PROCESSSORTFILTER_H

#include <QList>
#include <QSortFilterProxyModel>
#include <QString>

// Stands between ProcessList's model and its table.
//
// top's columns hold numbers written in different ways ("195584", "31.4", "3%", "-19"): they
// are compared as numbers, text as text (case-insensitive), numbers before text.
// Sorting is by a list of columns, each up or down: the first decides, the next ones only
// where it ties. The columns are kept by header name, so a refresh (the model emptied and
// filled again, maybe with other columns) keeps the order: call applySort() after it.
// The filter keeps the rows where any column contains the text.
class ProcessSortFilter : public QSortFilterProxyModel
{
    Q_OBJECT
public:
    struct SortKey
    {
        QString column;      // header name, as in the model
        Qt::SortOrder order = Qt::AscendingOrder;
        bool operator==(const SortKey &other) const { return column == other.column && order == other.order; }
    };

    explicit ProcessSortFilter(QObject *parent = nullptr);

    // a number in any of top's forms: "12", "-19", "31.4", "3%", "45M", "1.2G"
    static bool toNumber(const QString &text, double *value);
    // <0, 0, >0: numbers by value, before text; text case-insensitive
    static int compareValues(const QString &left, const QString &right);

    QList<SortKey> sortKeys() const { return keys; }
    void setSortKeys(const QList<SortKey> &sortKeys);
    // a click on a column's header: alone - by this column only (again - the other way round);
    // adding (Shift or Ctrl held) - this column after the others (again - the other way round,
    // a third time - left out)
    void headerClicked(int column, bool adding);
    // sorts again by the keys, their columns found by name in the model as it is now
    void applySort();
    // the filter's text; the rows it lets in again are sorted in (the sort is not dynamic)
    void setFilterText(const QString &text);
    // column of the first key, -1 when unsorted or the model has no such column
    int primaryColumn() const;
    // way of the first key found in the model (for the header's sort indicator)
    Qt::SortOrder primaryOrder() const;

    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

protected:
    bool lessThan(const QModelIndex &left, const QModelIndex &right) const override;

private:
    int columnByName(const QString &name) const;
    QString headerName(int column) const;

    QList<SortKey> keys;
    // keys' columns as found by applySort
    QList<int> keyColumns;
};

#endif // PROCESSSORTFILTER_H
