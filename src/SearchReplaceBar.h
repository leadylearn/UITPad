#ifndef SEARCHREPLACEBAR_H
#define SEARCHREPLACEBAR_H

#include <QString>
#include <QWidget>

class QCheckBox;
class QLineEdit;
class QToolButton;

class SearchReplaceBar : public QWidget
{
    Q_OBJECT

public:
    explicit SearchReplaceBar(QWidget *parent = nullptr);

    QString searchText() const;
    QString replacementText() const;
    void focusSearch();
    void focusReplacement();

signals:
    void findNextRequested(const QString &text, bool caseSensitive);
    void findPreviousRequested(const QString &text, bool caseSensitive);
    void replaceRequested(const QString &search,
                          const QString &replacement,
                          bool caseSensitive);
    void replaceAllRequested(const QString &search,
                             const QString &replacement,
                             bool caseSensitive);
    void closeRequested();

private:
    QLineEdit *m_searchEdit;
    QLineEdit *m_replaceEdit;
    QCheckBox *m_caseSensitive;
};

#endif // SEARCHREPLACEBAR_H
