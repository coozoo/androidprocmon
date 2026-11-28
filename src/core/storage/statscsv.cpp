/* Author: Yuriy Kuzin
 */
#include "statscsv.h"

#include "apppaths.h"
#include "parsers.h"

namespace StatsCsv {

void write(const QString &sessionFolder, const QString &appendFileName, const QString &logLine, const QString &headersList)
{
    QString filepath = AppPaths::statsDir() + sessionFolder + "/";
    parsers::writeStatCSVFile(filepath, appendFileName, logLine, headersList);
}

} // namespace StatsCsv
