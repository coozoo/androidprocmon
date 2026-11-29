/* Author: Yuriy Kuzin
 * Colours of the logcat view: each line by its level, and what is searched for.
 */
#ifndef LOGCATHIGHLIGHTER_H
#define LOGCATHIGHLIGHTER_H

#include <QSyntaxHighlighter>

class LogcatHighlighter : public QSyntaxHighlighter
{
    Q_OBJECT
public:
    explicit LogcatHighlighter(QTextDocument *document);

    //marked in every line (case-insensitive); empty: nothing
    void setSearch(const QString &text);

protected:
    void highlightBlock(const QString &text) override;

private:
    QString search;
};

#endif // LOGCATHIGHLIGHTER_H
