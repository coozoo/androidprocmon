/* Author: Yuriy Kuzin
 * Which chart rules are used: the built-in ones, or the user's force_chart_rules.json (as in qtrfpowermeter).
 */
#ifndef CHARTRULESFILE_H
#define CHARTRULESFILE_H

#include <QString>

// The built-in rules come with each version, so improved ones reach everybody. Who wants other
// charts puts force_chart_rules.json into the config folder: it is used instead, as long as it
// reads (else the built-in rules, and a warning).
namespace ChartRulesFile {

struct Rules
{
    QString top;         // "toprules" as compact JSON (chartManager's input)
    QString dumpsys;     // "dumpsysrules"
    QString source;      // the file they were read from
    QString warning;     // why force_chart_rules.json was not used; empty when all is well
};

QString overrideName();  // "force_chart_rules.json"

Rules load(const QString &configDir, const QString &bundledPath);

// Older versions copied the built-in rules to chart_rules.json once and used that copy for good.
// It goes: removed when it is the built-in one, kept as force_chart_rules.json when it differs
// (edited by the user, or older rules - either way what was used so far).
// return: what was done, for the log; empty when there was nothing to do
QString migrate(const QString &configDir, const QString &bundledPath);

} // namespace ChartRulesFile

#endif // CHARTRULESFILE_H
