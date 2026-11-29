/* Author: Yuriy Kuzin
 * Text put into the device's shell commands: process names come from the device (an app can name its
 * process as it likes), folders and names are typed. Quoted, they stay one word and run nothing.
 */
#ifndef SHELLQUOTE_H
#define SHELLQUOTE_H

#include <QString>

namespace Shell {

//one word for sh, whatever is in it: 'text', a ' inside as '\''
inline QString quote(const QString &text)
{
    QString quoted = text;
    quoted.replace('\'', "'\\''");
    return "'" + quoted + "'";
}

//text matched as it is by grep -E (its regex characters escaped)
inline QString escapeEre(const QString &text)
{
    static const QString special = "\\.[]()*+?{}|^$";
    QString escaped;
    for (const QChar c : text)
        {
            if (special.contains(c))
                {
                    escaped += '\\';
                }
            escaped += c;
        }
    return escaped;
}

} // namespace Shell

#endif // SHELLQUOTE_H
