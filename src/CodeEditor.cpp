#include "CodeEditor.h"
#include "CppHighlighter.h"

#include <QFileInfo>
#include <QFont>
#include <QFontDatabase>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QRegularExpression>
#include <QResizeEvent>
#include <QStringList>
#include <QTextBlock>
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
    if (caseSensitive)
        flags |= QTextDocument::FindCaseSensitively;
    return flags;
}

Qt::CaseSensitivity sensitivity(bool caseSensitive)
{
    return caseSensitive ? Qt::CaseSensitive : Qt::CaseInsensitive;
}

QFont editorFont()
{
    QFont font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    const QStringList preferred = {
        QStringLiteral("SF Mono"), QStringLiteral("Menlo"), QStringLiteral("JetBrains Mono"),
        QStringLiteral("Cascadia Code"), QStringLiteral("Consolas"),
        QStringLiteral("DejaVu Sans Mono")
    };
    const QStringList installed = QFontDatabase::families();
    for (const QString &family : preferred) {
        if (installed.contains(family)) {
            font.setFamily(family);
            break;
        }
    }
    font.setStyleHint(QFont::Monospace);
    font.setPointSize(13);
    return font;
}

}

CodeEditor::CodeEditor(QWidget *parent)
    : QPlainTextEdit(parent),
      m_highlighter(new CppHighlighter(document())),
      m_lineNumberArea(new LineNumberArea(this))
{
    setFont(editorFont());
    m_lineNumberArea->setFont(font());
    setFrameShape(QFrame::NoFrame);
    setLineWrapMode(QPlainTextEdit::NoWrap);
    setTabStopDistance(fontMetrics().horizontalAdvance(QLatin1Char(' ')) * 4);
    setCursorWidth(2);
    document()->setDocumentMargin(10);

    connect(this, &QPlainTextEdit::blockCountChanged,
            this, &CodeEditor::updateLineNumberAreaWidth);
    connect(this, &QPlainTextEdit::updateRequest,
            this, &CodeEditor::updateLineNumberArea);
    connect(this, &QPlainTextEdit::cursorPositionChanged, this, [this]() {
        refreshExtraSelections();
        m_lineNumberArea->update();
    });

    EditorTheme defaults;
    defaults.dark = true;
    defaults.background = QColor("#16191F");
    defaults.text = QColor("#E6E9EF");
    defaults.currentLine = QColor("#1E222A");
    defaults.selection = QColor("#2D4F7C");
    defaults.gutterBackground = QColor("#16191F");
    defaults.gutterText = QColor("#4B5263");
    defaults.gutterCurrentText = QColor("#C8CDD8");
    defaults.caret = QColor("#F5A524");
    defaults.bracketMatch = QColor("#3A4252");
    defaults.wordHighlight = QColor("#2A3140");
    setTheme(defaults);

    updateLineNumberAreaWidth();
    document()->setModified(false);
}

QString CodeEditor::filePath() const
{
    return m_filePath;
}

void CodeEditor::setFilePath(const QString &path)
{
    m_filePath = path;
}

QString CodeEditor::displayName() const
{
    return m_filePath.isEmpty() ? QStringLiteral("Sans titre")
                                : QFileInfo(m_filePath).fileName();
}

bool CodeEditor::isUntitledAndEmpty() const
{
    return m_filePath.isEmpty() && !document()->isModified() && document()->isEmpty();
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

bool CodeEditor::findPrevious(const QString &text, bool caseSensitive)
{
    if (text.isEmpty())
        return false;

    const QTextDocument::FindFlags flags = findFlags(caseSensitive) | QTextDocument::FindBackward;
    QTextCursor found = document()->find(text, textCursor(), flags);
    if (found.isNull()) {
        QTextCursor end(document());
        end.movePosition(QTextCursor::End);
        found = document()->find(text, end, flags);
    }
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
        clearAdditionalSelections();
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

int CodeEditor::countMatches(const QString &text, bool caseSensitive) const
{
    if (text.isEmpty())
        return 0;

    const QTextDocument::FindFlags flags = findFlags(caseSensitive);
    int count = 0;
    QTextCursor found = document()->find(text, QTextCursor(document()), flags);
    while (!found.isNull()) {
        ++count;
        found = document()->find(text, found, flags);
    }
    return count;
}

void CodeEditor::setTheme(const EditorTheme &theme)
{
    m_theme = theme;

    QPalette pal = palette();
    pal.setColor(QPalette::Base, theme.background);
    pal.setColor(QPalette::Window, theme.background);
    pal.setColor(QPalette::Text, theme.text);
    pal.setColor(QPalette::Highlight, theme.selection);
    pal.setColor(QPalette::HighlightedText, theme.text);
    pal.setColor(QPalette::PlaceholderText, theme.gutterText);
    setPalette(pal);
    viewport()->setPalette(pal);

    const bool wasModified = document()->isModified();
    m_highlighter->setDarkTheme(theme.dark);
    document()->setModified(wasModified);
    refreshExtraSelections();
    m_lineNumberArea->update();
}

int CodeEditor::lineNumberAreaWidth() const
{
    int digits = 2;
    int maximum = qMax(1, blockCount());
    while (maximum >= 100) {
        maximum /= 10;
        ++digits;
    }
    return 28 + fontMetrics().horizontalAdvance(QLatin1Char('9')) * digits;
}

void CodeEditor::updateLineNumberAreaWidth()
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
        updateLineNumberAreaWidth();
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
    painter.fillRect(event->rect(), m_theme.gutterBackground);
    painter.setFont(font());

    const int currentBlock = textCursor().blockNumber();
    QTextBlock block = firstVisibleBlock();
    int blockNumber = block.blockNumber();
    int top = qRound(blockBoundingGeometry(block).translated(contentOffset()).top());
    int bottom = top + qRound(blockBoundingRect(block).height());
    const int lineHeight = fontMetrics().height();
    const int rightPadding = 14;

    while (block.isValid() && top <= event->rect().bottom()) {
        if (block.isVisible() && bottom >= event->rect().top()) {
            painter.setPen(blockNumber == currentBlock ? m_theme.gutterCurrentText
                                                       : m_theme.gutterText);
            painter.drawText(0, top, m_lineNumberArea->width() - rightPadding, lineHeight,
                             Qt::AlignRight | Qt::AlignVCenter,
                             QString::number(blockNumber + 1));
        }

        block = block.next();
        top = bottom;
        bottom = top + qRound(blockBoundingRect(block).height());
        ++blockNumber;
    }
}

void CodeEditor::clearAdditionalSelections()
{
    if (m_additionalSelections.isEmpty())
        return;

    m_additionalSelections.clear();
    refreshExtraSelections();
}

int CodeEditor::cursorCount() const
{
    return m_additionalSelections.size() + 1;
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
    refreshExtraSelections();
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
    refreshExtraSelections();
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
    for (const QTextCursor &cursor : std::as_const(m_additionalSelections)) {
        QTextCursor caret = cursor;
        caret.clearSelection();
        const QRect rect = cursorRect(caret);
        painter.fillRect(QRect(rect.left(), rect.top(), 2, rect.height()), m_theme.caret);
    }
}

void CodeEditor::refreshExtraSelections()
{
    QList<QTextEdit::ExtraSelection> selections;

    if (!textCursor().hasSelection() && m_additionalSelections.isEmpty()) {
        QTextEdit::ExtraSelection line;
        line.format.setBackground(m_theme.currentLine);
        line.format.setProperty(QTextFormat::FullWidthSelection, true);
        line.cursor = textCursor();
        line.cursor.clearSelection();
        selections.append(line);
    }

    const QTextCursor main = textCursor();
    const QString selected = main.selectedText();
    static const QRegularExpression wordPattern(QStringLiteral("^\\w{2,}$"));
    if (m_additionalSelections.isEmpty() && wordPattern.match(selected).hasMatch()) {
        const QTextDocument::FindFlags flags = QTextDocument::FindCaseSensitively | QTextDocument::FindWholeWords;
        QTextCursor found = document()->find(selected, QTextCursor(document()), flags);
        int guard = 0;
        while (!found.isNull() && guard++ < 500) {
            if (found.selectionStart() != main.selectionStart()) {
                QTextEdit::ExtraSelection occurrence;
                occurrence.cursor = found;
                occurrence.format.setBackground(m_theme.wordHighlight);
                selections.append(occurrence);
            }
            found = document()->find(selected, found, flags);
        }
    }

    if (!main.hasSelection()) {
        int position = main.position();
        int match = matchingBracket(position);
        if (match < 0 && position > 0) {
            --position;
            match = matchingBracket(position);
        }
        if (match >= 0) {
            for (const int at : {position, match}) {
                QTextEdit::ExtraSelection bracket;
                bracket.cursor = QTextCursor(document());
                bracket.cursor.setPosition(at);
                bracket.cursor.setPosition(at + 1, QTextCursor::KeepAnchor);
                bracket.format.setBackground(m_theme.bracketMatch);
                bracket.format.setFontWeight(QFont::Bold);
                selections.append(bracket);
            }
        }
    }

    QColor highlight = m_theme.selection;
    highlight.setAlpha(170);
    for (const QTextCursor &cursor : std::as_const(m_additionalSelections)) {
        QTextEdit::ExtraSelection selection;
        selection.cursor = cursor;
        selection.format.setBackground(highlight);
        selections.append(selection);
    }

    setExtraSelections(selections);
    viewport()->update();
}

int CodeEditor::matchingBracket(int position) const
{
    const QChar ch = document()->characterAt(position);
    static const QString opening = QStringLiteral("([{");
    static const QString closing = QStringLiteral(")]}");

    int direction = 0;
    QChar open;
    QChar close;
    if (opening.contains(ch)) {
        direction = 1;
        open = ch;
        close = closing.at(opening.indexOf(ch));
    } else if (closing.contains(ch)) {
        direction = -1;
        close = ch;
        open = opening.at(closing.indexOf(ch));
    } else {
        return -1;
    }

    const int limit = qMin(document()->characterCount(), 20000);
    int depth = 0;
    int steps = 0;
    for (int i = position; i >= 0 && i < document()->characterCount() && steps < limit; i += direction, ++steps) {
        const QChar current = document()->characterAt(i);
        if (current == open)
            depth += direction;
        else if (current == close)
            depth -= direction;
        if (depth == 0)
            return i;
    }
    return -1;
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
