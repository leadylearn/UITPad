#ifndef CODEEDITOR_H
#define CODEEDITOR_H

#include <QList>
#include <QPlainTextEdit>
#include <QTextCursor>

class QKeyEvent;
class QMouseEvent;
class QPaintEvent;
class QWidget;

class CodeEditor : public QPlainTextEdit
{
    Q_OBJECT

public:
    explicit CodeEditor(QWidget *parent = nullptr);

    bool findNext(const QString &text, bool caseSensitive);
    bool replaceCurrent(const QString &search, const QString &replacement, bool caseSensitive);
    int replaceAll(const QString &search, const QString &replacement, bool caseSensitive);

    void clearAdditionalSelections();
    bool addNextOccurrence();
    void applyToAllSelections(const QString &text, bool backspace, bool deleteForward);

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    void refreshAdditionalSelections();
    void removeDuplicateCursors();

    QList<QTextCursor> m_additionalSelections;
};

#endif
