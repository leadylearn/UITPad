#ifndef SEARCHREPLACEBAR_H
#define SEARCHREPLACEBAR_H

#include <QString>
#include <QWidget>

class QLabel;
class QLineEdit;
class QToolButton;

class SearchReplaceBar : public QWidget
{
    Q_OBJECT

public:
    explicit SearchReplaceBar(QWidget *parent = nullptr);

    QString searchText() const;
    QString replacementText() const;
    bool caseSensitive() const;
    void setSearchText(const QString &text);
    void focusSearch();
    void focusReplacement();
    void setMatchInfo(const QString &text, bool error);

signals:
    void findNextRequested(const QString &text, bool caseSensitive);
    void findPreviousRequested(const QString &text, bool caseSensitive);
    void replaceRequested(const QString &search, const QString &replacement, bool caseSensitive);
    void replaceAllRequested(const QString &search, const QString &replacement, bool caseSensitive);
    void searchChanged(const QString &text, bool caseSensitive);
    void closeRequested();

private:
    QLineEdit *m_searchEdit;
    QLineEdit *m_replaceEdit;
    QToolButton *m_caseButton;
    QLabel *m_matchLabel;
};

#endif
