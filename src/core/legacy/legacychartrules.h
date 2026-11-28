/* Author: Yuriy Kuzin
 * Legacy chart rule math moved verbatim out of chartManager (phase 0 of the refactor).
 * Behaviour is pinned by golden tests in tests/; don't change logic here without updating them.
 */
#ifndef LEGACYCHARTRULES_H
#define LEGACYCHARTRULES_H

#include <QString>

namespace legacy {

double evaluateChartRule(const QString &graphrule, const QString &headersString, const QString &dataString);
double getValueByHeader(QString header, QString headersString, QString dataString);

} // namespace legacy

#endif // LEGACYCHARTRULES_H
