#include "SearchReplaceBar.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QShortcut>
#include <QStyle>
#include <QToolButton>

namespace {

QToolButton *makeIconButton(const QString &text, const QString &tip, QWidget *parent)
{
    auto *button = new QToolButton(parent);
    button->setText(text);
    button->setToolTip(tip);
    button->setObjectName(QStringLiteral("barIconButton"));
    button->setFixedSize(30, 30);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

}

SearchReplaceBar::SearchReplaceBar(QWidget *parent)
    : QWidget(parent),
      m_searchEdit(new QLineEdit(this)),
      m_replaceEdit(new QLineEdit(this)),
      m_caseButton(makeIconButton(QStringLiteral("Aa"), QStringLiteral("Respecter la casse"), this)),
      m_matchLabel(new QLabel(this))
{
    setObjectName(QStringLiteral("searchReplaceBar"));
    setAttribute(Qt::WA_StyledBackground, true);

    m_searchEdit->setPlaceholderText(QStringLiteral("Rechercher"));
    m_searchEdit->setClearButtonEnabled(true);
    m_replaceEdit->setPlaceholderText(QStringLiteral("Remplacer par"));
    m_replaceEdit->setClearButtonEnabled(true);
    m_caseButton->setCheckable(true);
    m_matchLabel->setObjectName(QStringLiteral("matchLabel"));
    m_matchLabel->setMinimumWidth(90);
    m_matchLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    QToolButton *previousButton = makeIconButton(QStringLiteral("↑"), QStringLiteral("Occurrence précédente (Maj+Entrée)"), this);
    QToolButton *nextButton = makeIconButton(QStringLiteral("↓"), QStringLiteral("Occurrence suivante (Entrée)"), this);
    QToolButton *closeButton = makeIconButton(QStringLiteral("✕"), QStringLiteral("Fermer (Échap)"), this);

    auto *replaceButton = new QPushButton(QStringLiteral("Remplacer"), this);
    auto *replaceAllButton = new QPushButton(QStringLiteral("Tout remplacer"), this);
    replaceButton->setCursor(Qt::PointingHandCursor);
    replaceAllButton->setCursor(Qt::PointingHandCursor);

    auto *layout = new QGridLayout(this);
    layout->setContentsMargins(12, 10, 10, 10);
    layout->setHorizontalSpacing(6);
    layout->setVerticalSpacing(8);
    layout->addWidget(m_searchEdit, 0, 0);
    layout->addWidget(m_caseButton, 0, 1);
    layout->addWidget(m_matchLabel, 0, 2);
    layout->addWidget(previousButton, 0, 3);
    layout->addWidget(nextButton, 0, 4);
    layout->addWidget(closeButton, 0, 5);
    layout->addWidget(m_replaceEdit, 1, 0);

    auto *replaceButtons = new QHBoxLayout;
    replaceButtons->setSpacing(6);
    replaceButtons->addWidget(replaceButton);
    replaceButtons->addWidget(replaceAllButton);
    layout->addLayout(replaceButtons, 1, 1, 1, 5);
    layout->setColumnStretch(0, 1);
    setFixedWidth(560);

    auto emitSearchChanged = [this]() {
        emit searchChanged(searchText(), caseSensitive());
    };
    connect(m_searchEdit, &QLineEdit::textChanged, this, emitSearchChanged);
    connect(m_caseButton, &QToolButton::toggled, this, emitSearchChanged);

    connect(previousButton, &QToolButton::clicked, this, [this]() {
        emit findPreviousRequested(searchText(), caseSensitive());
    });
    connect(nextButton, &QToolButton::clicked, this, [this]() {
        emit findNextRequested(searchText(), caseSensitive());
    });
    connect(m_searchEdit, &QLineEdit::returnPressed, this, [this]() {
        emit findNextRequested(searchText(), caseSensitive());
    });
    connect(replaceButton, &QPushButton::clicked, this, [this]() {
        emit replaceRequested(searchText(), replacementText(), caseSensitive());
    });
    connect(m_replaceEdit, &QLineEdit::returnPressed, this, [this]() {
        emit replaceRequested(searchText(), replacementText(), caseSensitive());
    });
    connect(replaceAllButton, &QPushButton::clicked, this, [this]() {
        emit replaceAllRequested(searchText(), replacementText(), caseSensitive());
    });
    connect(closeButton, &QToolButton::clicked, this, &SearchReplaceBar::closeRequested);

    auto *previousShortcut = new QShortcut(QKeySequence(Qt::SHIFT | Qt::Key_Return), m_searchEdit);
    previousShortcut->setContext(Qt::WidgetShortcut);
    connect(previousShortcut, &QShortcut::activated, this, [this]() {
        emit findPreviousRequested(searchText(), caseSensitive());
    });

    auto *escapeShortcut = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    escapeShortcut->setContext(Qt::WidgetWithChildrenShortcut);
    connect(escapeShortcut, &QShortcut::activated, this, &SearchReplaceBar::closeRequested);
}

QString SearchReplaceBar::searchText() const
{
    return m_searchEdit->text();
}

QString SearchReplaceBar::replacementText() const
{
    return m_replaceEdit->text();
}

bool SearchReplaceBar::caseSensitive() const
{
    return m_caseButton->isChecked();
}

void SearchReplaceBar::setSearchText(const QString &text)
{
    m_searchEdit->setText(text);
}

void SearchReplaceBar::focusSearch()
{
    m_searchEdit->setFocus();
    m_searchEdit->selectAll();
}

void SearchReplaceBar::focusReplacement()
{
    m_replaceEdit->setFocus();
    m_replaceEdit->selectAll();
}

void SearchReplaceBar::setMatchInfo(const QString &text, bool error)
{
    m_matchLabel->setText(text);
    m_matchLabel->setProperty("error", error);
    m_matchLabel->style()->unpolish(m_matchLabel);
    m_matchLabel->style()->polish(m_matchLabel);
}
