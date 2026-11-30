#include "CppHighlighter.h"

#include <QColor>
#include <QFont>
#include <QStringList>
#include <QTextDocument>

namespace {

enum BlockState { Normal = 0, InsideComment = 1 };

QTextCharFormat makeFormat(const QColor &color, bool bold = false, bool italic = false)
{
    QTextCharFormat format;
    format.setForeground(color);
    if (bold)
        format.setFontWeight(QFont::Bold);
    format.setFontItalic(italic);
    return format;
}

}

CppHighlighter::CppHighlighter(QTextDocument *parent)
    : QSyntaxHighlighter(parent)
{
    const QStringList keywords = {
        "alignas", "auto", "bool", "break", "case", "catch", "char", "class",
        "const", "constexpr", "continue", "default", "delete", "do", "double",
        "else", "enum", "explicit", "extern", "false", "final", "float", "for",
        "friend", "if", "inline", "int", "long", "namespace", "new", "noexcept",
        "nullptr", "operator", "override", "private", "protected", "public",
        "return", "short", "signed", "sizeof", "static", "static_cast", "struct",
        "switch", "template", "this", "throw", "true", "try", "typedef",
        "typename", "union", "unsigned", "using", "virtual", "void", "volatile",
        "while", "signals", "slots", "emit"
    };

    Rule keywordRule;
    keywordRule.pattern = QRegularExpression(QStringLiteral("\\b(?:%1)\\b").arg(keywords.join('|')));
    keywordRule.format = makeFormat(QColor("#3B82F6"), true);
    m_rules.append(keywordRule);

    Rule qtTypeRule;
    qtTypeRule.pattern = QRegularExpression(QStringLiteral("\\bQ[A-Z][A-Za-z0-9]*\\b"));
    qtTypeRule.format = makeFormat(QColor("#A855F7"));
    m_rules.append(qtTypeRule);

    Rule numberRule;
    numberRule.pattern = QRegularExpression(
        QStringLiteral("\\b(?:0[xX][0-9A-Fa-f]+|\\d+(?:\\.\\d+)?(?:[eE][+-]?\\d+)?)[uUlLfF]*\\b"));
    numberRule.format = makeFormat(QColor("#D97706"));
    m_rules.append(numberRule);

    m_stringFormat = makeFormat(QColor("#16A34A"));
    m_preprocessorFormat = makeFormat(QColor("#DB2777"));
    m_commentFormat = makeFormat(QColor("#6B7280"), false, true);
}

void CppHighlighter::highlightBlock(const QString &text)
{
    for (const Rule &rule : std::as_const(m_rules)) {
        QRegularExpressionMatchIterator it = rule.pattern.globalMatch(text);
        while (it.hasNext()) {
            const QRegularExpressionMatch match = it.next();
            setFormat(match.capturedStart(), match.capturedLength(), rule.format);
        }
    }

    const bool continuesComment = previousBlockState() == InsideComment;
    if (!continuesComment && text.trimmed().startsWith(QLatin1Char('#')))
        setFormat(0, text.length(), m_preprocessorFormat);

    setCurrentBlockState(Normal);

    const int length = text.length();
    int i = 0;

    if (continuesComment) {
        const int end = text.indexOf(QStringLiteral("*/"));
        if (end == -1) {
            setFormat(0, length, m_commentFormat);
            setCurrentBlockState(InsideComment);
            return;
        }
        setFormat(0, end + 2, m_commentFormat);
        i = end + 2;
    }

    while (i < length) {
        const QChar ch = text.at(i);

        if (ch == QLatin1Char('"') || ch == QLatin1Char('\'')) {
            int j = i + 1;
            while (j < length && text.at(j) != ch) {
                if (text.at(j) == QLatin1Char('\\'))
                    ++j;
                ++j;
            }
            const int end = qMin(j, length - 1);
            setFormat(i, end - i + 1, m_stringFormat);
            i = end + 1;
            continue;
        }

        if (ch == QLatin1Char('/') && i + 1 < length) {
            const QChar next = text.at(i + 1);
            if (next == QLatin1Char('/')) {
                setFormat(i, length - i, m_commentFormat);
                return;
            }
            if (next == QLatin1Char('*')) {
                const int end = text.indexOf(QStringLiteral("*/"), i + 2);
                if (end == -1) {
                    setFormat(i, length - i, m_commentFormat);
                    setCurrentBlockState(InsideComment);
                    return;
                }
                setFormat(i, end + 2 - i, m_commentFormat);
                i = end + 2;
                continue;
            }
        }

        ++i;
    }
}
