/* Author: Yuriy Kuzin
 * Chart rule math, moved verbatim out of chartManager.
 * Behaviour is pinned by golden tests in tests/; don't change logic here without updating them.
 */
#ifndef CHARTRULES_H
#define CHARTRULES_H

#include <QString>

namespace parsers {

double evaluateChartRule(const QString &graphrule, const QString &headersString, const QString &dataString);
double getValueByHeader(QString header, QString headersString, QString dataString);

} // namespace parsers

#endif // CHARTRULES_H
