#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>

class QCloseEvent;
class QAction;
class QLabel;
class CodeEditor;
class QMenuBar;
class QTabBar;
class QToolButton;
class SearchReplaceBar;

// Assemble l'éditeur, ses menus et la barre de recherche.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

    void newFile();
    void openFile();
    bool saveFile();
    bool saveFileAs();

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    bool maybeSave();
    void setTheme(bool dark);
    void createMenus();
    void updateTitle();
    void updateStatus();
    void updateDocumentLabels();
    void createEditorPanel();
    void showSearchBar(bool focusReplacement);
    void toggleTheme();

    CodeEditor *m_editor;
    SearchReplaceBar *m_searchBar;
    QLabel *m_statusLabel;
    QLabel *m_savedLabel;
    QLabel *m_pathLabel;
    QLabel *m_documentNameLabel;
    QTabBar *m_tabs;
    QMenuBar *m_menuBar;
    QAction *m_themeAction;

    QString m_currentPath;
    bool m_darkTheme;
};

#endif // MAINWINDOW_H
