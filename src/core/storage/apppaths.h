/* Author: Yuriy Kuzin
 * Where the program keeps its files.
 */
#ifndef APPPATHS_H
#define APPPATHS_H

#include <QString>

namespace AppPaths {

//filters_list, exec_history, chart_rules.json and the settings
//Windows: next to the program; Linux and macOS: <config location>/<application name>
QString configDir();

//root of csv logs and saved charts, ends with '/'
//Windows: <program dir>/stats/; Linux and macOS: ~/androidprocmon/stats/
QString statsDir();

} // namespace AppPaths

#endif // APPPATHS_H
