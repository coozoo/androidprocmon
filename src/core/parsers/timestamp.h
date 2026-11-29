/* Author: Yuriy Kuzin
 * The time of a monitor's row: in its table, its csv file and on the charts.
 */
#ifndef TIMESTAMP_H
#define TIMESTAMP_H

#include <QDateTime>
#include <QString>

namespace Timestamp {

// ISO 8601 with milliseconds and a space (spreadsheets read it as date and time):
// "2026-11-29 10:00:00.123". Before 0.93: "29/11/2026_10:00:00".
inline QString format()
{
    return QStringLiteral("yyyy-MM-dd hh:mm:ss.zzz");
}

inline QString now()
{
    return QDateTime::currentDateTime().toString(format());
}

// a row's time in any of the forms it was written in; invalid when none
inline QDateTime parse(const QString &time)
{
    QDateTime parsed = QDateTime::fromString(time, format());
    if (!parsed.isValid())
        {
            parsed = QDateTime::fromString(time, Qt::ISODateWithMs);
        }
    if (!parsed.isValid())
        {
            parsed = QDateTime::fromString(time, "dd/MM/yyyy_hh:mm:ss");
        }
    return parsed;
}

} // namespace Timestamp

#endif // TIMESTAMP_H
