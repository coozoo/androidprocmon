/* Author: Yuriy Kuzin
 * Csv logs of the monitors: <stats dir>/<session folder>/<name>.csv
 */
#ifndef STATSCSV_H
#define STATSCSV_H

#include <QString>

namespace StatsCsv {

/* Function to write parsed data into CSV file
 * sessionFolder - folder of this run of the program (date and time it started)
 * appendFileName - some part of file name
 * logLine - actually lin with data
 * headersList - headears
 * currently csv can be jammed because dumpsys data can add columns on the fly
 */
void write(const QString &sessionFolder, const QString &appendFileName, const QString &logLine, const QString &headersList);
//a name usable as a file name in the run's folder (only letters, digits, '.', '_', '-'; no leading dot)
QString fileName(const QString &name);
//a number for the csv: one decimal, "12" not "12.0"
QString number(double value);

} // namespace StatsCsv

#endif // STATSCSV_H
