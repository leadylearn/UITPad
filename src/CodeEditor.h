#ifndef CODEEDITOR_H
#define CODEEDITOR_H

#include <QList>
#include <QPlainTextEdit>
#include <QTextCursor>

class QKeyEvent;
class QMouseEvent;
class QPaintEvent;
class QResizeEvent;
class CppHighlighter;
class LineNumberArea;
class QWidget;

// Specialise la zone de texte Qt pour l'edition de code source.
class CodeEditor : public QPlainTextEdit
{
    Q_OBJECT

public:
    explicit CodeEditor(QWidget *parent = nullptr);

    bool findNext(const QString &text, bool caseSensitive);
    bool findPrevious(const QString &text, bool caseSensitive);
    bool replaceCurrent(const QString &search, const QString &replacement,
                        bool caseSensitive);
    int replaceAll(const QString &search, const QString &replacement,
                   bool caseSensitive);
    void setDarkTheme(bool dark);

    void clearAdditionalSelections();
    bool addNextOccurrence();
    void applyToAllSelections(const QString &text, bool backspace, bool deleteForward);

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    friend class LineNumberArea;

    int lineNumberAreaWidth() const;
    void lineNumberAreaPaintEvent(QPaintEvent *event);
    void updateLineNumberArea(const QRect &rect, int dy);
    void updateLineNumberAreaWidth(int newBlockCount);
    void refreshAdditionalSelections();
    void removeDuplicateCursors();

    QList<QTextCursor> m_additionalSelections;
    CppHighlighter *m_highlighter;
    LineNumberArea *m_lineNumberArea;
};

#endif // CODEEDITOR_H
