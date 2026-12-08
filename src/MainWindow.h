#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>

class QAction;
class QCloseEvent;
class QLabel;
class QTabWidget;
class QToolButton;
class CodeEditor;
class SearchReplaceBar;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

    CodeEditor *currentEditor() const;
    int documentCount() const;

    CodeEditor *newFile();
    void openFile();
    bool openPath(const QString &path);
    bool saveFile();
    bool saveFileAs();
    bool closeTab(int index);
    void setTheme(bool dark);
    bool isDarkTheme() const;
    void showSearchBar(bool focusReplacement);

protected:
    void closeEvent(QCloseEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void buildInterface();
    void createMenus();
    CodeEditor *editorAt(int index) const;
    CodeEditor *createEditor();
    bool maybeSave(CodeEditor *editor);
    bool writeFile(CodeEditor *editor, const QString &path);
    bool saveEditor(CodeEditor *editor);
    bool saveEditorAs(CodeEditor *editor);
    void updateTabTitle(CodeEditor *editor);
    void updateWindowState();
    void updateStatus();
    void updateMatchInfo();
    void positionSearchBar();
    void applyEditorTheme(CodeEditor *editor);

    QTabWidget *m_tabs;
    SearchReplaceBar *m_searchBar;
    QLabel *m_positionLabel;
    QLabel *m_cursorsLabel;
    QLabel *m_saveStateLabel;
    QLabel *m_languageLabel;
    QToolButton *m_themeButton;
    QAction *m_themeAction;
    bool m_darkTheme;
};

#endif
