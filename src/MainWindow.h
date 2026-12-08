#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QList>
#include <QMainWindow>
#include <QPair>
#include <QString>
#include <QStringList>

#include "Icons.h"

class QAction;
class QAbstractButton;
class QCloseEvent;
class QFileSystemModel;
class QLabel;
class QSplitter;
class QStackedWidget;
class QTabBar;
class QToolButton;
class QTreeView;
class QVBoxLayout;
class CodeEditor;
class SearchReplaceBar;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

    CodeEditor *currentEditor() const;
    int documentCount() const;
    bool isWelcomeVisible() const;

    CodeEditor *newFile();
    void openFile();
    void openFolder();
    bool openPath(const QString &path);
    void setFolder(const QString &path);
    bool saveFile();
    bool saveFileAs();
    bool closeTab(int index);
    void setTheme(bool dark);
    bool isDarkTheme() const;
    void showSearchBar(bool focusReplacement);
    void setSidebarVisible(bool visible);

protected:
    void closeEvent(QCloseEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QWidget *buildActivityBar();
    QWidget *buildSidebar();
    QWidget *buildWelcomePage();
    QWidget *buildEditorPage();
    void createMenus();
    QToolButton *iconButton(IconKind kind, const QString &tip, const QString &objectName, QWidget *parent);
    void refreshIcons();
    void rebuildRecentList();
    void addRecentFile(const QString &path);

    CodeEditor *editorAt(int index) const;
    int indexOfEditor(CodeEditor *editor) const;
    CodeEditor *createEditor();
    bool maybeSave(CodeEditor *editor);
    bool writeFile(CodeEditor *editor, const QString &path);
    bool saveEditor(CodeEditor *editor);
    bool saveEditorAs(CodeEditor *editor);
    void showCurrentEditor();
    void updateTabTitle(CodeEditor *editor);
    void updateWindowState();
    void updateStatus();
    void updateBreadcrumb();
    void updateMatchInfo();
    void positionSearchBar();

    QSplitter *m_splitter;
    QWidget *m_sidebar;
    QStackedWidget *m_sidebarStack;
    QTreeView *m_tree;
    QFileSystemModel *m_fsModel;
    QLabel *m_folderLabel;
    QString m_folderPath;

    QStackedWidget *m_pages;
    QWidget *m_welcomePage;
    QWidget *m_editorPage;
    QVBoxLayout *m_recentLayout;
    QTabBar *m_tabBar;
    QStackedWidget *m_editorStack;
    QLabel *m_breadcrumb;
    QLabel *m_languagePill;
    SearchReplaceBar *m_searchBar;

    QToolButton *m_explorerButton;
    QToolButton *m_themeButton;
    QList<QPair<QAbstractButton *, IconKind>> m_iconButtons;

    QLabel *m_folderStatus;
    QLabel *m_positionLabel;
    QLabel *m_cursorsLabel;
    QLabel *m_saveStateLabel;
    QLabel *m_encodingLabel;

    QAction *m_themeAction;
    QAction *m_sidebarAction;
    QStringList m_recentFiles;
    bool m_darkTheme;
};

#endif
