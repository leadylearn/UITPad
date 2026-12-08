#ifndef CODEEDITOR_H
#define CODEEDITOR_H

#include <QColor>
#include <QList>
#include <QPlainTextEdit>
#include <QString>
#include <QTextCursor>

class QKeyEvent;
class QMouseEvent;
class QPaintEvent;
class QResizeEvent;
class QWidget;
class CppHighlighter;
class LineNumberArea;

struct EditorTheme
{
    bool dark = true;
    QColor background;
    QColor text;
    QColor currentLine;
    QColor selection;
    QColor gutterBackground;
    QColor gutterText;
    QColor gutterCurrentText;
    QColor caret;
    QColor bracketMatch;
    QColor wordHighlight;
};

class CodeEditor : public QPlainTextEdit
{
    Q_OBJECT

public:
    explicit CodeEditor(QWidget *parent = nullptr);

    bool findNext(const QString &text, bool caseSensitive);
    bool findPrevious(const QString &text, bool caseSensitive);
    bool replaceCurrent(const QString &search, const QString &replacement, bool caseSensitive);
    int replaceAll(const QString &search, const QString &replacement, bool caseSensitive);
    int countMatches(const QString &text, bool caseSensitive) const;

    void setTheme(const EditorTheme &theme);

    QString filePath() const;
    void setFilePath(const QString &path);
    QString displayName() const;
    bool isUntitledAndEmpty() const;

    void clearAdditionalSelections();
    bool addNextOccurrence();
    void applyToAllSelections(const QString &text, bool backspace, bool deleteForward);
    int cursorCount() const;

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
    void updateLineNumberAreaWidth();
    void refreshExtraSelections();
    void removeDuplicateCursors();
    int matchingBracket(int position) const;

    QList<QTextCursor> m_additionalSelections;
    CppHighlighter *m_highlighter;
    LineNumberArea *m_lineNumberArea;
    EditorTheme m_theme;
    QString m_filePath;
};

#endif
