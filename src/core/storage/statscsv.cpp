/* Author: Yuriy Kuzin
 */
#include "statscsv.h"

#include "apppaths.h"
#include "parsers.h"
#include <QRegularExpression>
#include <cmath>

namespace StatsCsv {

void write(const QString &sessionFolder, const QString &appendFileName, const QString &logLine, const QString &headersList)
{
    QString filepath = AppPaths::statsDir() + sessionFolder + "/";
    parsers::writeStatCSVFile(filepath, fileName(appendFileName), logLine, headersList);
}

QString fileName(const QString &name)
{
    //process names come from the device: "/system/bin/vold", "com.app:remote" (':' is no file name on Windows),
    //even "../x"; one file in the run's folder whatever they are
    static const QRegularExpression unsafe("[^A-Za-z0-9._-]");
    QString safe = name;
    safe.replace(unsafe, "_");
    while (safe.startsWith('.'))
        {
            safe.remove(0, 1);
        }
    return safe.isEmpty() ? QString("_") : safe;
}

QString number(double value)
{
    static const QRegularExpression zeroDecimal("\\.0$");
    return QString::number(std::round(value * 10) / 10, 'f', 1).remove(zeroDecimal);
}

} // namespace StatsCsv
