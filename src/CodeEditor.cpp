#include "CodeEditor.h"

#include <QColor>
#include <QFont>
#include <QFontDatabase>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QTextDocument>
#include <QWidget>

namespace {

QTextDocument::FindFlags findFlags(bool caseSensitive)
{
    QTextDocument::FindFlags flags;
    if (caseSensitive)
        flags |= QTextDocument::FindCaseSensitively;
    return flags;
}

Qt::CaseSensitivity sensitivity(bool caseSensitive)
{
    return caseSensitive ? Qt::CaseSensitive : Qt::CaseInsensitive;
}

}

CodeEditor::CodeEditor(QWidget *parent)
    : QPlainTextEdit(parent)
{
    QFont editorFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    editorFont.setPointSize(12);
    setFont(editorFont);
    setPlaceholderText(QStringLiteral("Écrivez votre code ici…"));
    setLineWrapMode(QPlainTextEdit::NoWrap);
    setTabStopDistance(fontMetrics().horizontalAdvance(QLatin1Char(' ')) * 4);
}

bool CodeEditor::findNext(const QString &text, bool caseSensitive)
{
    if (text.isEmpty())
        return false;

    const QTextDocument::FindFlags flags = findFlags(caseSensitive);
    QTextCursor found = document()->find(text, textCursor(), flags);
    if (found.isNull())
        found = document()->find(text, QTextCursor(document()), flags);
    if (found.isNull())
        return false;

    clearAdditionalSelections();
    setTextCursor(found);
    return true;
}

bool CodeEditor::replaceCurrent(const QString &search, const QString &replacement, bool caseSensitive)
{
    if (search.isEmpty())
        return false;

    QTextCursor cursor = textCursor();
    const bool selectionMatches = cursor.hasSelection()
        && QString::compare(cursor.selectedText(), search, sensitivity(caseSensitive)) == 0;

    if (selectionMatches) {
        cursor.insertText(replacement);
        setTextCursor(cursor);
        findNext(search, caseSensitive);
        return true;
    }

    return findNext(search, caseSensitive);
}

int CodeEditor::replaceAll(const QString &search, const QString &replacement, bool caseSensitive)
{
    if (search.isEmpty())
        return 0;

    clearAdditionalSelections();

    const QTextDocument::FindFlags flags = findFlags(caseSensitive);
    QTextCursor editBlock(document());
    editBlock.beginEditBlock();

    int count = 0;
    QTextCursor found = document()->find(search, QTextCursor(document()), flags);
    while (!found.isNull()) {
        found.insertText(replacement);
        ++count;
        found = document()->find(search, found, flags);
    }

    editBlock.endEditBlock();
    return count;
}

void CodeEditor::clearAdditionalSelections()
{
    if (m_additionalSelections.isEmpty())
        return;

    m_additionalSelections.clear();
    refreshAdditionalSelections();
}

bool CodeEditor::addNextOccurrence()
{
    QTextCursor current = textCursor();

    if (!current.hasSelection()) {
        current.select(QTextCursor::WordUnderCursor);
        if (!current.hasSelection())
            return false;
        setTextCursor(current);
        return true;
    }

    const QString word = current.selectedText();
    const QTextDocument::FindFlags flags = QTextDocument::FindCaseSensitively;

    QTextCursor found = document()->find(word, current, flags);
    if (found.isNull())
        found = document()->find(word, QTextCursor(document()), flags);
    if (found.isNull() || found.selectionStart() == current.selectionStart())
        return false;

    for (const QTextCursor &cursor : std::as_const(m_additionalSelections)) {
        if (cursor.selectionStart() == found.selectionStart())
            return false;
    }

    m_additionalSelections.append(current);
    setTextCursor(found);
    refreshAdditionalSelections();
    return true;
}

void CodeEditor::applyToAllSelections(const QString &text, bool backspace, bool deleteForward)
{
    QTextCursor main = textCursor();
    main.beginEditBlock();

    auto edit = [&](QTextCursor &cursor) {
        if (cursor.hasSelection()) {
            cursor.removeSelectedText();
            if (!text.isEmpty())
                cursor.insertText(text);
        } else if (backspace) {
            cursor.deletePreviousChar();
        } else if (deleteForward) {
            cursor.deleteChar();
        } else {
            cursor.insertText(text);
        }
    };

    for (QTextCursor &cursor : m_additionalSelections)
        edit(cursor);
    edit(main);

    main.endEditBlock();
    setTextCursor(main);
    removeDuplicateCursors();
    refreshAdditionalSelections();
}

void CodeEditor::keyPressEvent(QKeyEvent *event)
{
    const Qt::KeyboardModifiers modifiers = event->modifiers();

    if (event->key() == Qt::Key_D && (modifiers & Qt::ControlModifier)) {
        addNextOccurrence();
        return;
    }

    if (m_additionalSelections.isEmpty()) {
        QPlainTextEdit::keyPressEvent(event);
        return;
    }

    switch (event->key()) {
    case Qt::Key_Control:
    case Qt::Key_Meta:
    case Qt::Key_Shift:
    case Qt::Key_Alt:
    case Qt::Key_AltGr:
    case Qt::Key_CapsLock:
        QPlainTextEdit::keyPressEvent(event);
        return;
    case Qt::Key_Escape:
        clearAdditionalSelections();
        return;
    case Qt::Key_Backspace:
        applyToAllSelections(QString(), true, false);
        return;
    case Qt::Key_Delete:
        applyToAllSelections(QString(), false, true);
        return;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        applyToAllSelections(QStringLiteral("\n"), false, false);
        return;
    case Qt::Key_Tab:
        applyToAllSelections(QStringLiteral("\t"), false, false);
        return;
    default:
        break;
    }

    const QString typed = event->text();
    const bool shortcut = modifiers & (Qt::ControlModifier | Qt::MetaModifier);
    if (!shortcut && !typed.isEmpty() && typed.at(0).isPrint()) {
        applyToAllSelections(typed, false, false);
        return;
    }

    clearAdditionalSelections();
    QPlainTextEdit::keyPressEvent(event);
}

void CodeEditor::mousePressEvent(QMouseEvent *event)
{
    clearAdditionalSelections();
    QPlainTextEdit::mousePressEvent(event);
}

void CodeEditor::paintEvent(QPaintEvent *event)
{
    QPlainTextEdit::paintEvent(event);

    if (m_additionalSelections.isEmpty())
        return;

    QPainter painter(viewport());
    const QColor caretColor = palette().color(QPalette::Text);
    for (const QTextCursor &cursor : std::as_const(m_additionalSelections)) {
        QTextCursor caret = cursor;
        caret.clearSelection();
        const QRect rect = cursorRect(caret);
        painter.fillRect(QRect(rect.left(), rect.top(), 2, rect.height()), caretColor);
    }
}

void CodeEditor::refreshAdditionalSelections()
{
    QList<QTextEdit::ExtraSelection> selections;
    QColor highlight = palette().color(QPalette::Highlight);
    highlight.setAlpha(110);

    for (const QTextCursor &cursor : std::as_const(m_additionalSelections)) {
        QTextEdit::ExtraSelection selection;
        selection.cursor = cursor;
        selection.format.setBackground(highlight);
        selections.append(selection);
    }

    setExtraSelections(selections);
    viewport()->update();
}

void CodeEditor::removeDuplicateCursors()
{
    const int mainPosition = textCursor().position();
    QList<QTextCursor> unique;

    for (const QTextCursor &cursor : std::as_const(m_additionalSelections)) {
        if (cursor.position() == mainPosition)
            continue;
        bool seen = false;
        for (const QTextCursor &kept : std::as_const(unique)) {
            if (kept.position() == cursor.position()) {
                seen = true;
                break;
            }
        }
        if (!seen)
            unique.append(cursor);
    }

    m_additionalSelections = unique;
}
