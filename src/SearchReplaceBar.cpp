#include "SearchReplaceBar.h"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLineEdit>
#include <QPushButton>
#include <QShortcut>
#include <QToolButton>
#include <QVBoxLayout>

SearchReplaceBar::SearchReplaceBar(QWidget *parent)
    : QWidget(parent),
      m_searchEdit(new QLineEdit(this)),
      m_replaceEdit(new QLineEdit(this)),
      m_caseSensitive(new QCheckBox(QStringLiteral("Aa"), this))
{
    setObjectName(QStringLiteral("searchReplaceBar"));
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 8, 10, 8);
    layout->setSpacing(6);

    auto *searchRow = new QHBoxLayout;
    searchRow->setSpacing(6);
    m_searchEdit->setPlaceholderText(QStringLiteral("Rechercher"));
    m_searchEdit->setClearButtonEnabled(true);
    m_caseSensitive->setToolTip(QStringLiteral("Respecter la casse"));
    m_caseSensitive->setChecked(false);

    auto *previousButton = new QToolButton(this);
    previousButton->setText(QStringLiteral("↑"));
    previousButton->setToolTip(QStringLiteral("Occurrence précédente"));
    auto *nextButton = new QToolButton(this);
    nextButton->setText(QStringLiteral("↓"));
    nextButton->setToolTip(QStringLiteral("Occurrence suivante"));
    auto *closeButton = new QToolButton(this);
    closeButton->setText(QStringLiteral("×"));
    closeButton->setToolTip(QStringLiteral("Fermer"));

    searchRow->addWidget(m_searchEdit, 1);
    searchRow->addWidget(m_caseSensitive);
    searchRow->addWidget(previousButton);
    searchRow->addWidget(nextButton);
    searchRow->addWidget(closeButton);

    auto *replaceRow = new QHBoxLayout;
    replaceRow->setSpacing(6);
    m_replaceEdit->setPlaceholderText(QStringLiteral("Remplacer par"));
    m_replaceEdit->setClearButtonEnabled(true);

    auto *replaceButton = new QPushButton(QStringLiteral("Remplacer"), this);
    auto *replaceAllButton = new QPushButton(QStringLiteral("Tout remplacer"), this);
    replaceRow->addWidget(m_replaceEdit, 1);
    replaceRow->addWidget(replaceButton);
    replaceRow->addWidget(replaceAllButton);

    layout->addLayout(searchRow);
    layout->addLayout(replaceRow);

    connect(previousButton, &QToolButton::clicked, this, [this]() {
        emit findPreviousRequested(searchText(), m_caseSensitive->isChecked());
    });
    connect(nextButton, &QToolButton::clicked, this, [this]() {
        emit findNextRequested(searchText(), m_caseSensitive->isChecked());
    });
    connect(replaceButton, &QPushButton::clicked, this, [this]() {
        emit replaceRequested(searchText(), replacementText(), m_caseSensitive->isChecked());
    });
    connect(replaceAllButton, &QPushButton::clicked, this, [this]() {
        emit replaceAllRequested(searchText(), replacementText(), m_caseSensitive->isChecked());
    });
    connect(m_searchEdit, &QLineEdit::returnPressed, this, [this]() {
        emit findNextRequested(searchText(), m_caseSensitive->isChecked());
    });
    connect(m_replaceEdit, &QLineEdit::returnPressed, this, [this]() {
        emit replaceRequested(searchText(), replacementText(), m_caseSensitive->isChecked());
    });
    connect(closeButton, &QToolButton::clicked, this, &SearchReplaceBar::closeRequested);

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
