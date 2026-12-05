/* Author: Yuriy Kuzin
 */
#include "logcathighlighter.h"

#include <QTextCharFormat>
#include "logcatentry.h"

LogcatHighlighter::LogcatHighlighter(QTextDocument *document) : QSyntaxHighlighter(document)
{
}

void LogcatHighlighter::setSearch(const QString &text)
{
    if (text != search)
        {
            search = text;
            rehighlight();
        }
}

void LogcatHighlighter::highlightBlock(const QString &text)
{
    //what colours the line, without parse()'s regular expressions (every line drawn comes here)
    const Logcat::Entry entry = Logcat::scan(text);
    if (entry.valid)
        {
            QTextCharFormat line;
            switch (entry.level.unicode())
                {
                case 'V': line.setForeground(QColor(128, 128, 128)); break;
                case 'D': line.setForeground(QColor(30, 90, 200)); break;
                case 'I': line.setForeground(QColor(0, 120, 40)); break;
                case 'W': line.setForeground(QColor(200, 110, 0)); break;
                case 'E': line.setForeground(QColor(210, 0, 0)); break;
                default:  line.setForeground(QColor(170, 0, 0)); line.setFontWeight(QFont::Bold); break;
                }
            //what ended an app stands out on a red ground
            if (Logcat::isCrash(entry))
                {
                    line.setBackground(QColor(255, 222, 222));
                }
            setFormat(0, int(text.size()), line);
            //the level letter itself stands out
            QTextCharFormat level = line;
            level.setFontWeight(QFont::Bold);
            setFormat(entry.levelStart, 1, level);
        }
    if (!search.isEmpty())
        {
            QTextCharFormat found;
            found.setBackground(QColor(255, 235, 0));
            for (qsizetype at = text.indexOf(search, 0, Qt::CaseInsensitive); at >= 0;
                 at = text.indexOf(search, at + search.size(), Qt::CaseInsensitive))
                {
                    setFormat(int(at), int(search.size()), found);
                }
        }
}
