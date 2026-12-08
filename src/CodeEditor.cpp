#include "CodeEditor.h"
#include "CppHighlighter.h"

#include <QColor>
#include <QFont>
#include <QFontDatabase>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QResizeEvent>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QWidget>
#include <utility>

class LineNumberArea : public QWidget
{
public:
    explicit LineNumberArea(CodeEditor *editor)
        : QWidget(editor),
          m_editor(editor)
    {
    }

    QSize sizeHint() const override
    {
        return QSize(m_editor->lineNumberAreaWidth(), 0);
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        m_editor->lineNumberAreaPaintEvent(event);
    }

private:
    CodeEditor *m_editor;
};

namespace {

QTextDocument::FindFlags findFlags(bool caseSensitive)
{
    QTextDocument::FindFlags flags;
    if (caseSensitive) {
        flags |= QTextDocument::FindCaseSensitively;
    }
    return flags;
}

Qt::CaseSensitivity sensitivity(bool caseSensitive)
{
    return caseSensitive ? Qt::CaseSensitive : Qt::CaseInsensitive;
}

}

CodeEditor::CodeEditor(QWidget *parent)
    : QPlainTextEdit(parent),
      m_highlighter(new CppHighlighter(document())),
      m_lineNumberArea(new LineNumberArea(this))
{
    // Une police a chasse fixe aligne les caracteres et facilite la lecture du code.
    QFont editorFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    editorFont.setPointSize(12);
    setFont(editorFont);

    // Le texte indicatif disparait lorsque l'utilisateur commence a saisir du texte.
    setPlaceholderText(QStringLiteral("Écrivez votre code ici…"));

    // Garde les longues lignes sur une seule ligne, comme dans un editeur de code.
    setLineWrapMode(QPlainTextEdit::NoWrap);
    setTabStopDistance(fontMetrics().horizontalAdvance(QLatin1Char(' ')) * 4);

    connect(this, &QPlainTextEdit::blockCountChanged,
            this, &CodeEditor::updateLineNumberAreaWidth);
    connect(this, &QPlainTextEdit::updateRequest,
            this, &CodeEditor::updateLineNumberArea);
    connect(this, &QPlainTextEdit::cursorPositionChanged,
            m_lineNumberArea, qOverload<>(&QWidget::update));
    updateLineNumberAreaWidth(0);
}

bool CodeEditor::findNext(const QString &text, bool caseSensitive)
{
    if (text.isEmpty())
        return false;

    clearAdditionalSelections();
    const QTextDocument::FindFlags flags = findFlags(caseSensitive);
    QTextCursor found = document()->find(text, textCursor(), flags);
    if (found.isNull())
        found = document()->find(text, QTextCursor(document()), flags);
    if (found.isNull())
        return false;

    setTextCursor(found);
    return true;
}

bool CodeEditor::findPrevious(const QString &text, bool caseSensitive)
{
    if (text.isEmpty())
        return false;

    clearAdditionalSelections();
    const QTextDocument::FindFlags flags =
        findFlags(caseSensitive) | QTextDocument::FindBackward;
    QTextCursor found = document()->find(text, textCursor(), flags);
    if (found.isNull()) {
        QTextCursor end(document());
        end.movePosition(QTextCursor::End);
        found = document()->find(text, end, flags);
    }
    if (found.isNull())
        return false;

    setTextCursor(found);
    return true;
}

bool CodeEditor::replaceCurrent(const QString &search, const QString &replacement,
                                bool caseSensitive)
{
    if (search.isEmpty())
        return false;

    clearAdditionalSelections();
    QTextCursor cursor = textCursor();
    if (!cursor.hasSelection()
        || cursor.selectedText().compare(search, sensitivity(caseSensitive)) != 0) {
        if (!findNext(search, caseSensitive))
            return false;
        cursor = textCursor();
    }

    cursor.insertText(replacement);
    setTextCursor(cursor);
    findNext(search, caseSensitive);
    return true;
}

void CodeEditor::setDarkTheme(bool dark)
{
    m_highlighter->setDarkTheme(dark);
    m_lineNumberArea->update();
}

int CodeEditor::lineNumberAreaWidth() const
{
    int digits = 1;
    int maximum = qMax(1, blockCount());
    while (maximum >= 10) {
        maximum /= 10;
        ++digits;
    }
    return 14 + fontMetrics().horizontalAdvance(QLatin1Char('9')) * digits;
}

void CodeEditor::updateLineNumberAreaWidth(int)
{
    setViewportMargins(lineNumberAreaWidth(), 0, 0, 0);
}

void CodeEditor::updateLineNumberArea(const QRect &rect, int dy)
{
    if (dy)
        m_lineNumberArea->scroll(0, dy);
    else
        m_lineNumberArea->update(0, rect.y(), m_lineNumberArea->width(), rect.height());

    if (rect.contains(viewport()->rect()))
        updateLineNumberAreaWidth(0);
}

void CodeEditor::resizeEvent(QResizeEvent *event)
{
    QPlainTextEdit::resizeEvent(event);
    const QRect contents = contentsRect();
    m_lineNumberArea->setGeometry(
        QRect(contents.left(), contents.top(), lineNumberAreaWidth(), contents.height()));
}

void CodeEditor::lineNumberAreaPaintEvent(QPaintEvent *event)
{
    QPainter painter(m_lineNumberArea);
    painter.fillRect(event->rect(), palette().color(QPalette::Base).darker(112));

    QTextBlock block = firstVisibleBlock();
    int blockNumber = block.blockNumber();
    int top = qRound(blockBoundingGeometry(block).translated(contentOffset()).top());
    int bottom = top + qRound(blockBoundingRect(block).height());

    while (block.isValid() && top <= event->rect().bottom()) {
        if (block.isVisible() && bottom >= event->rect().top()) {
            painter.setPen(palette().color(QPalette::Text));
            painter.drawText(0, top, m_lineNumberArea->width() - 6,
                             fontMetrics().height(), Qt::AlignRight,
                             QString::number(blockNumber + 1));
        }

        block = block.next();
        if (!block.isValid())
            break;
        top = bottom;
        bottom = top + qRound(blockBoundingRect(block).height());
        ++blockNumber;
    }
}

int CodeEditor::replaceAll(const QString &search, const QString &replacement,
                           bool caseSensitive)
{
    if (search.isEmpty())
        return 0;

    clearAdditionalSelections();
    const QTextDocument::FindFlags flags = findFlags(caseSensitive);

    QTextCursor editBlock(document());
    editBlock.beginEditBlock();
    int replacements = 0;
    QTextCursor searchCursor(document());
    QTextCursor match = document()->find(search, searchCursor, flags);
    while (!match.isNull()) {
        match.insertText(replacement);
        searchCursor = match;
        ++replacements;
        match = document()->find(search, searchCursor, flags);
    }
    editBlock.endEditBlock();
    return replacements;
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
