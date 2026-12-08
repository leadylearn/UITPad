#include "MainWindow.h"

#include "CodeEditor.h"
#include "SearchReplaceBar.h"

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPalette>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStyle>
#include <QSaveFile>
#include <QSignalBlocker>
#include <QStatusBar>
#include <QStringConverter>
#include <QTabBar>
#include <QTabWidget>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextStream>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>

namespace {

struct UiTheme
{
    QString chrome;
    QString surface;
    QString panel;
    QString raised;
    QString border;
    QString text;
    QString muted;
    QString accent;
    QString accentText;
    QString hover;
    QString danger;
    QString success;
};

UiTheme uiTheme(bool dark)
{
    if (dark) {
        return {QStringLiteral("#0F1115"), QStringLiteral("#16191F"), QStringLiteral("#1B1F27"),
                QStringLiteral("#232834"), QStringLiteral("#262B35"), QStringLiteral("#E6E9EF"),
                QStringLiteral("#8B93A3"), QStringLiteral("#F0A04B"), QStringLiteral("#1A1206"),
                QStringLiteral("#242A35"), QStringLiteral("#F87171"), QStringLiteral("#6CCB8F")};
    }
    return {QStringLiteral("#F3F4F6"), QStringLiteral("#FFFFFF"), QStringLiteral("#FFFFFF"),
            QStringLiteral("#F7F8FA"), QStringLiteral("#E2E5EA"), QStringLiteral("#1F2430"),
            QStringLiteral("#6B7280"), QStringLiteral("#D9782A"), QStringLiteral("#FFFFFF"),
            QStringLiteral("#E9ECF1"), QStringLiteral("#DC2626"), QStringLiteral("#2F8F57")};
}

EditorTheme editorTheme(bool dark)
{
    EditorTheme theme;
    theme.dark = dark;
    if (dark) {
        theme.background = QColor("#16191F");
        theme.text = QColor("#E6E9EF");
        theme.currentLine = QColor("#1D2129");
        theme.selection = QColor("#2D4F7C");
        theme.gutterBackground = QColor("#16191F");
        theme.gutterText = QColor("#4B5263");
        theme.gutterCurrentText = QColor("#C8CDD8");
        theme.caret = QColor("#F0A04B");
    } else {
        theme.background = QColor("#FFFFFF");
        theme.text = QColor("#1F2430");
        theme.currentLine = QColor("#F5F7FA");
        theme.selection = QColor("#CFE0FA");
        theme.gutterBackground = QColor("#FFFFFF");
        theme.gutterText = QColor("#B4BAC5");
        theme.gutterCurrentText = QColor("#3B4252");
        theme.caret = QColor("#D9782A");
    }
    return theme;
}

QString styleSheetFor(const UiTheme &t)
{
    QString css = QStringLiteral(R"(
QMainWindow, #centralSurface { background: %chrome%; }
QMenuBar { background: %chrome%; color: %text%; border-bottom: 1px solid %border%; padding: 2px 8px; }
QMenuBar::item { background: transparent; padding: 6px 10px; border-radius: 6px; }
QMenuBar::item:selected { background: %hover%; }
QMenu { background: %panel%; color: %text%; border: 1px solid %border%; border-radius: 8px; padding: 6px; }
QMenu::item { padding: 6px 28px 6px 14px; border-radius: 5px; }
QMenu::item:selected { background: %hover%; }
QMenu::separator { height: 1px; background: %border%; margin: 5px 8px; }
#topBar { background: %chrome%; border-bottom: 1px solid %border%; }
#brandLogo { background: %accent%; color: %accentText%; border-radius: 7px; font-weight: 700; }
#brandName { color: %text%; font-size: 15px; font-weight: 600; }
#brandSubtitle { color: %muted%; font-size: 12px; }
#topButton { color: %text%; background: transparent; border: 1px solid transparent; border-radius: 7px; padding: 5px 11px; }
#topButton:hover { background: %hover%; }
#topButton:pressed { background: %border%; }
#themeButton { color: %text%; background: %raised%; border: 1px solid %border%; border-radius: 7px; padding: 5px 12px; }
#themeButton:hover { background: %hover%; }
#topSeparator { background: %border%; }
QTabWidget::pane { border: none; background: %surface%; }
QTabWidget::tab-bar { left: 0px; }
QTabBar { background: %chrome%; }
QTabBar::tab { background: transparent; color: %muted%; padding: 8px 14px 8px 16px; margin-right: 1px; border: none; border-top: 2px solid transparent; min-width: 90px; }
QTabBar::tab:hover { color: %text%; background: %hover%; }
QTabBar::tab:selected { color: %text%; background: %surface%; border-top: 2px solid %accent%; }
#tabCloseButton { color: %muted%; background: transparent; border: none; border-radius: 4px; font-size: 10px; padding: 0px; }
#tabCloseButton:hover { color: %text%; background: %border%; }
#newTabButton { color: %muted%; background: transparent; border: none; border-radius: 6px; font-size: 17px; padding: 0px 9px 2px 9px; margin: 3px 6px; }
#newTabButton:hover { color: %text%; background: %hover%; }
#searchReplaceBar { background: %panel%; border: 1px solid %border%; border-radius: 10px; }
#searchReplaceBar QLineEdit { background: %raised%; color: %text%; border: 1px solid %border%; border-radius: 6px; padding: 5px 8px; selection-background-color: %accent%; selection-color: %accentText%; }
#searchReplaceBar QLineEdit:focus { border: 1px solid %accent%; }
#barIconButton { color: %muted%; background: transparent; border: 1px solid transparent; border-radius: 6px; font-size: 13px; }
#barIconButton:hover { color: %text%; background: %hover%; }
#barIconButton:checked { color: %accentText%; background: %accent%; }
#searchReplaceBar QPushButton { color: %text%; background: %raised%; border: 1px solid %border%; border-radius: 6px; padding: 5px 12px; }
#searchReplaceBar QPushButton:hover { background: %hover%; }
#matchLabel { color: %muted%; font-size: 12px; padding-right: 4px; }
#matchLabel[error="true"] { color: %danger%; }
QStatusBar { background: %chrome%; color: %muted%; border-top: 1px solid %border%; }
QStatusBar::item { border: none; }
QStatusBar QLabel { color: %muted%; padding: 0px 10px; font-size: 12px; }
#saveStateLabel[modified="true"] { color: %accent%; }
#saveStateLabel[modified="false"] { color: %success%; }
QScrollBar:vertical { background: transparent; width: 12px; margin: 0px; }
QScrollBar:horizontal { background: transparent; height: 12px; margin: 0px; }
QScrollBar::handle { background: %border%; border-radius: 4px; margin: 2px; min-height: 28px; min-width: 28px; }
QScrollBar::handle:hover { background: %muted%; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0px; height: 0px; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }
QToolTip { background: %panel%; color: %text%; border: 1px solid %border%; padding: 4px 6px; }
)");
    css.replace(QStringLiteral("%chrome%"), t.chrome);
    css.replace(QStringLiteral("%surface%"), t.surface);
    css.replace(QStringLiteral("%panel%"), t.panel);
    css.replace(QStringLiteral("%raised%"), t.raised);
    css.replace(QStringLiteral("%border%"), t.border);
    css.replace(QStringLiteral("%text%"), t.text);
    css.replace(QStringLiteral("%muted%"), t.muted);
    css.replace(QStringLiteral("%accentText%"), t.accentText);
    css.replace(QStringLiteral("%accent%"), t.accent);
    css.replace(QStringLiteral("%hover%"), t.hover);
    css.replace(QStringLiteral("%danger%"), t.danger);
    css.replace(QStringLiteral("%success%"), t.success);
    return css;
}

QPalette paletteFor(const UiTheme &t)
{
    QPalette pal;
    pal.setColor(QPalette::Window, QColor(t.chrome));
    pal.setColor(QPalette::WindowText, QColor(t.text));
    pal.setColor(QPalette::Base, QColor(t.surface));
    pal.setColor(QPalette::AlternateBase, QColor(t.raised));
    pal.setColor(QPalette::Text, QColor(t.text));
    pal.setColor(QPalette::Button, QColor(t.raised));
    pal.setColor(QPalette::ButtonText, QColor(t.text));
    pal.setColor(QPalette::Highlight, QColor(t.accent));
    pal.setColor(QPalette::HighlightedText, QColor(t.accentText));
    pal.setColor(QPalette::ToolTipBase, QColor(t.panel));
    pal.setColor(QPalette::ToolTipText, QColor(t.text));
    pal.setColor(QPalette::PlaceholderText, QColor(t.muted));
    pal.setColor(QPalette::Mid, QColor(t.border));
    return pal;
}

QToolButton *makeTopButton(const QString &text, const QString &tip, QWidget *parent)
{
    auto *button = new QToolButton(parent);
    button->setObjectName(QStringLiteral("topButton"));
    button->setText(text);
    button->setToolTip(tip);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

QString shortcutText(const QKeySequence &sequence)
{
    return sequence.toString(QKeySequence::NativeText);
}

}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      m_tabs(nullptr),
      m_searchBar(nullptr),
      m_positionLabel(new QLabel(this)),
      m_cursorsLabel(new QLabel(this)),
      m_saveStateLabel(new QLabel(this)),
      m_languageLabel(new QLabel(QStringLiteral("C++  ·  UTF-8"), this)),
      m_themeButton(nullptr),
      m_themeAction(nullptr),
      m_darkTheme(true)
{
    resize(1180, 760);
    setMinimumSize(720, 480);

    buildInterface();
    createMenus();

    statusBar()->setSizeGripEnabled(false);
    statusBar()->addWidget(m_positionLabel);
    statusBar()->addWidget(m_cursorsLabel);
    m_saveStateLabel->setObjectName(QStringLiteral("saveStateLabel"));
    statusBar()->addPermanentWidget(m_saveStateLabel);
    statusBar()->addPermanentWidget(m_languageLabel);

    newFile();
    setTheme(true);
}

void MainWindow::buildInterface()
{
    auto *central = new QWidget(this);
    central->setObjectName(QStringLiteral("centralSurface"));
    auto *layout = new QVBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    auto *topBar = new QWidget(central);
    topBar->setObjectName(QStringLiteral("topBar"));
    topBar->setAttribute(Qt::WA_StyledBackground, true);
    topBar->setFixedHeight(52);
    auto *topLayout = new QHBoxLayout(topBar);
    topLayout->setContentsMargins(16, 0, 14, 0);
    topLayout->setSpacing(6);

    auto *logo = new QLabel(QStringLiteral("</>"), topBar);
    logo->setObjectName(QStringLiteral("brandLogo"));
    logo->setAlignment(Qt::AlignCenter);
    logo->setFixedSize(30, 30);
    auto *name = new QLabel(QStringLiteral("UIT-Pad"), topBar);
    name->setObjectName(QStringLiteral("brandName"));
    auto *subtitle = new QLabel(QStringLiteral("Éditeur C++"), topBar);
    subtitle->setObjectName(QStringLiteral("brandSubtitle"));
    topLayout->addWidget(logo);
    topLayout->addSpacing(4);
    topLayout->addWidget(name);
    topLayout->addSpacing(2);
    topLayout->addWidget(subtitle);
    topLayout->addStretch();

    QToolButton *newButton = makeTopButton(QStringLiteral("Nouveau"),
        QStringLiteral("Nouveau document (%1)").arg(shortcutText(QKeySequence::New)), topBar);
    QToolButton *openButton = makeTopButton(QStringLiteral("Ouvrir"),
        QStringLiteral("Ouvrir un fichier (%1)").arg(shortcutText(QKeySequence::Open)), topBar);
    QToolButton *saveButton = makeTopButton(QStringLiteral("Enregistrer"),
        QStringLiteral("Enregistrer (%1)").arg(shortcutText(QKeySequence::Save)), topBar);
    QToolButton *searchButton = makeTopButton(QStringLiteral("Rechercher"),
        QStringLiteral("Rechercher et remplacer (%1)").arg(shortcutText(QKeySequence::Find)), topBar);
    connect(newButton, &QToolButton::clicked, this, [this]() { newFile(); });
    connect(openButton, &QToolButton::clicked, this, &MainWindow::openFile);
    connect(saveButton, &QToolButton::clicked, this, &MainWindow::saveFile);
    connect(searchButton, &QToolButton::clicked, this, [this]() { showSearchBar(false); });

    auto *separator = new QFrame(topBar);
    separator->setObjectName(QStringLiteral("topSeparator"));
    separator->setFixedSize(1, 22);

    m_themeButton = new QToolButton(topBar);
    m_themeButton->setObjectName(QStringLiteral("themeButton"));
    m_themeButton->setCursor(Qt::PointingHandCursor);
    m_themeButton->setToolTip(QStringLiteral("Changer de thème"));
    connect(m_themeButton, &QToolButton::clicked, this, [this]() { setTheme(!m_darkTheme); });

    topLayout->addWidget(newButton);
    topLayout->addWidget(openButton);
    topLayout->addWidget(saveButton);
    topLayout->addWidget(searchButton);
    topLayout->addSpacing(6);
    topLayout->addWidget(separator);
    topLayout->addSpacing(6);
    topLayout->addWidget(m_themeButton);
    layout->addWidget(topBar);

    m_tabs = new QTabWidget(central);
    m_tabs->setDocumentMode(true);
    m_tabs->setTabsClosable(false);
    m_tabs->setMovable(true);
    m_tabs->setUsesScrollButtons(true);
    m_tabs->setElideMode(Qt::ElideMiddle);
    m_tabs->tabBar()->setExpanding(false);
    m_tabs->tabBar()->setDrawBase(false);

    auto *newTabButton = new QToolButton(m_tabs);
    newTabButton->setObjectName(QStringLiteral("newTabButton"));
    newTabButton->setText(QStringLiteral("+"));
    newTabButton->setToolTip(QStringLiteral("Nouvel onglet (%1)").arg(shortcutText(QKeySequence::New)));
    newTabButton->setCursor(Qt::PointingHandCursor);
    connect(newTabButton, &QToolButton::clicked, this, [this]() { newFile(); });
    m_tabs->setCornerWidget(newTabButton, Qt::TopRightCorner);

    connect(m_tabs, &QTabWidget::currentChanged, this, [this]() {
        updateWindowState();
        updateStatus();
        updateMatchInfo();
        if (CodeEditor *editor = currentEditor())
            editor->setFocus();
    });
    m_tabs->installEventFilter(this);
    layout->addWidget(m_tabs, 1);

    m_searchBar = new SearchReplaceBar(m_tabs);
    m_searchBar->hide();

    connect(m_searchBar, &SearchReplaceBar::searchChanged, this, [this]() { updateMatchInfo(); });
    connect(m_searchBar, &SearchReplaceBar::findNextRequested, this,
            [this](const QString &text, bool caseSensitive) {
                if (CodeEditor *editor = currentEditor()) {
                    if (!editor->findNext(text, caseSensitive) && !text.isEmpty())
                        m_searchBar->setMatchInfo(QStringLiteral("Aucun résultat"), true);
                }
            });
    connect(m_searchBar, &SearchReplaceBar::findPreviousRequested, this,
            [this](const QString &text, bool caseSensitive) {
                if (CodeEditor *editor = currentEditor()) {
                    if (!editor->findPrevious(text, caseSensitive) && !text.isEmpty())
                        m_searchBar->setMatchInfo(QStringLiteral("Aucun résultat"), true);
                }
            });
    connect(m_searchBar, &SearchReplaceBar::replaceRequested, this,
            [this](const QString &search, const QString &replacement, bool caseSensitive) {
                if (CodeEditor *editor = currentEditor()) {
                    editor->replaceCurrent(search, replacement, caseSensitive);
                    updateMatchInfo();
                }
            });
    connect(m_searchBar, &SearchReplaceBar::replaceAllRequested, this,
            [this](const QString &search, const QString &replacement, bool caseSensitive) {
                if (CodeEditor *editor = currentEditor()) {
                    const int count = editor->replaceAll(search, replacement, caseSensitive);
                    updateMatchInfo();
                    statusBar()->showMessage(
                        count == 0 ? QStringLiteral("Aucun remplacement")
                                   : QStringLiteral("%1 remplacement(s) effectué(s)").arg(count),
                        3000);
                }
            });
    connect(m_searchBar, &SearchReplaceBar::closeRequested, this, [this]() {
        m_searchBar->hide();
        if (CodeEditor *editor = currentEditor())
            editor->setFocus();
    });

    setCentralWidget(central);
}

void MainWindow::createMenus()
{
    QMenu *fileMenu = menuBar()->addMenu(QStringLiteral("&Fichier"));
    QAction *newAction = fileMenu->addAction(QStringLiteral("Nouveau"));
    newAction->setShortcut(QKeySequence::New);
    connect(newAction, &QAction::triggered, this, [this]() { newFile(); });

    QAction *openAction = fileMenu->addAction(QStringLiteral("Ouvrir…"));
    openAction->setShortcut(QKeySequence::Open);
    connect(openAction, &QAction::triggered, this, &MainWindow::openFile);

    fileMenu->addSeparator();
    QAction *saveAction = fileMenu->addAction(QStringLiteral("Enregistrer"));
    saveAction->setShortcut(QKeySequence::Save);
    connect(saveAction, &QAction::triggered, this, &MainWindow::saveFile);

    QAction *saveAsAction = fileMenu->addAction(QStringLiteral("Enregistrer sous…"));
    saveAsAction->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S));
    connect(saveAsAction, &QAction::triggered, this, &MainWindow::saveFileAs);

    fileMenu->addSeparator();
    QAction *closeAction = fileMenu->addAction(QStringLiteral("Fermer l'onglet"));
    closeAction->setShortcut(QKeySequence::Close);
    connect(closeAction, &QAction::triggered, this, [this]() { closeTab(m_tabs->currentIndex()); });

    QAction *quitAction = fileMenu->addAction(QStringLiteral("Quitter"));
    quitAction->setShortcut(QKeySequence::Quit);
    quitAction->setMenuRole(QAction::QuitRole);
    connect(quitAction, &QAction::triggered, this, &QWidget::close);

    QMenu *editMenu = menuBar()->addMenu(QStringLiteral("&Édition"));
    auto addEditorAction = [this, editMenu](const QString &text, const QKeySequence &shortcut,
                                            void (QPlainTextEdit::*slot)()) {
        QAction *action = editMenu->addAction(text);
        action->setShortcut(shortcut);
        connect(action, &QAction::triggered, this, [this, slot]() {
            if (CodeEditor *editor = currentEditor())
                (editor->*slot)();
        });
        return action;
    };
    addEditorAction(QStringLiteral("Annuler"), QKeySequence::Undo, &QPlainTextEdit::undo);
    addEditorAction(QStringLiteral("Rétablir"), QKeySequence::Redo, &QPlainTextEdit::redo);
    editMenu->addSeparator();
    addEditorAction(QStringLiteral("Couper"), QKeySequence::Cut, &QPlainTextEdit::cut);
    addEditorAction(QStringLiteral("Copier"), QKeySequence::Copy, &QPlainTextEdit::copy);
    addEditorAction(QStringLiteral("Coller"), QKeySequence::Paste, &QPlainTextEdit::paste);
    addEditorAction(QStringLiteral("Tout sélectionner"), QKeySequence::SelectAll, &QPlainTextEdit::selectAll);

    editMenu->addSeparator();
    QAction *findAction = editMenu->addAction(QStringLiteral("Rechercher…"));
    findAction->setShortcut(QKeySequence::Find);
    connect(findAction, &QAction::triggered, this, [this]() { showSearchBar(false); });

    QAction *replaceAction = editMenu->addAction(QStringLiteral("Remplacer…"));
#ifdef Q_OS_MACOS
    replaceAction->setShortcut(QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_F));
#else
    replaceAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_H));
#endif
    connect(replaceAction, &QAction::triggered, this, [this]() { showSearchBar(true); });

    QAction *findNextAction = editMenu->addAction(QStringLiteral("Occurrence suivante"));
    findNextAction->setShortcut(QKeySequence::FindNext);
    connect(findNextAction, &QAction::triggered, this, [this]() {
        if (CodeEditor *editor = currentEditor())
            editor->findNext(m_searchBar->searchText(), m_searchBar->caseSensitive());
    });

    QAction *findPreviousAction = editMenu->addAction(QStringLiteral("Occurrence précédente"));
    findPreviousAction->setShortcut(QKeySequence::FindPrevious);
    connect(findPreviousAction, &QAction::triggered, this, [this]() {
        if (CodeEditor *editor = currentEditor())
            editor->findPrevious(m_searchBar->searchText(), m_searchBar->caseSensitive());
    });

    editMenu->addSeparator();
    QAction *multiAction = editMenu->addAction(QStringLiteral("Ajouter l'occurrence suivante"));
    multiAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_D));
    connect(multiAction, &QAction::triggered, this, [this]() {
        if (CodeEditor *editor = currentEditor()) {
            editor->addNextOccurrence();
            updateStatus();
        }
    });

    QMenu *viewMenu = menuBar()->addMenu(QStringLiteral("&Affichage"));
    m_themeAction = viewMenu->addAction(QStringLiteral("Thème sombre"));
    m_themeAction->setCheckable(true);
    m_themeAction->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_L));
    connect(m_themeAction, &QAction::toggled, this, &MainWindow::setTheme);

    QAction *fullScreenAction = viewMenu->addAction(QStringLiteral("Plein écran"));
    fullScreenAction->setShortcut(QKeySequence::FullScreen);
    connect(fullScreenAction, &QAction::triggered, this, [this]() {
        isFullScreen() ? showNormal() : showFullScreen();
    });

    QMenu *helpMenu = menuBar()->addMenu(QStringLiteral("&Aide"));
    QAction *aboutAction = helpMenu->addAction(QStringLiteral("À propos de UIT-Pad"));
    aboutAction->setMenuRole(QAction::AboutRole);
    connect(aboutAction, &QAction::triggered, this, [this]() {
        QMessageBox::about(this, QStringLiteral("À propos de UIT-Pad"),
                           QStringLiteral("<b>UIT-Pad</b><br>Éditeur de code C++ réalisé avec Qt Widgets."));
    });
}

CodeEditor *MainWindow::editorAt(int index) const
{
    return qobject_cast<CodeEditor *>(m_tabs->widget(index));
}

CodeEditor *MainWindow::currentEditor() const
{
    return qobject_cast<CodeEditor *>(m_tabs->currentWidget());
}

int MainWindow::documentCount() const
{
    return m_tabs->count();
}

CodeEditor *MainWindow::createEditor()
{
    auto *editor = new CodeEditor(m_tabs);
    editor->setPlaceholderText(QStringLiteral("Écrivez votre code ici…"));
    applyEditorTheme(editor);

    connect(editor->document(), &QTextDocument::modificationChanged, this, [this, editor]() {
        updateTabTitle(editor);
        if (editor == currentEditor()) {
            updateWindowState();
            updateStatus();
        }
    });
    connect(editor, &QPlainTextEdit::cursorPositionChanged, this, [this, editor]() {
        if (editor == currentEditor())
            updateStatus();
    });
    connect(editor, &QPlainTextEdit::textChanged, this, [this, editor]() {
        if (editor == currentEditor() && m_searchBar->isVisible())
            updateMatchInfo();
    });
    return editor;
}

CodeEditor *MainWindow::newFile()
{
    CodeEditor *editor = createEditor();
    const int index = m_tabs->addTab(editor, editor->displayName());

    auto *closeButton = new QToolButton(m_tabs->tabBar());
    closeButton->setObjectName(QStringLiteral("tabCloseButton"));
    closeButton->setText(QStringLiteral("✕"));
    closeButton->setToolTip(QStringLiteral("Fermer l'onglet (%1)").arg(shortcutText(QKeySequence::Close)));
    closeButton->setFixedSize(18, 18);
    closeButton->setCursor(Qt::PointingHandCursor);
    connect(closeButton, &QToolButton::clicked, this, [this, editor]() {
        closeTab(m_tabs->indexOf(editor));
    });
    m_tabs->tabBar()->setTabButton(index, QTabBar::RightSide, closeButton);

    updateTabTitle(editor);
    m_tabs->setCurrentIndex(index);
    editor->setFocus();
    return editor;
}

void MainWindow::openFile()
{
    const QString start = currentEditor() && !currentEditor()->filePath().isEmpty()
                              ? QFileInfo(currentEditor()->filePath()).absolutePath()
                              : QString();
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("Ouvrir un fichier"), start,
        QStringLiteral("Fichiers C++ et texte (*.cpp *.cc *.cxx *.h *.hpp *.txt);;Tous les fichiers (*)"));
    if (!path.isEmpty())
        openPath(path);
}

bool MainWindow::openPath(const QString &path)
{
    const QString canonical = QFileInfo(path).canonicalFilePath();
    for (int i = 0; i < m_tabs->count(); ++i) {
        CodeEditor *editor = editorAt(i);
        if (!editor->filePath().isEmpty()
            && QFileInfo(editor->filePath()).canonicalFilePath() == canonical) {
            m_tabs->setCurrentIndex(i);
            return true;
        }
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::critical(this, QStringLiteral("Ouverture impossible"),
                              QStringLiteral("Impossible d'ouvrir « %1 » :\n%2")
                                  .arg(QFileInfo(path).fileName(), file.errorString()));
        return false;
    }
    QTextStream input(&file);
    input.setEncoding(QStringConverter::Utf8);
    const QString content = input.readAll();

    CodeEditor *editor = currentEditor();
    if (!editor || !editor->isUntitledAndEmpty())
        editor = newFile();

    editor->setPlainText(content);
    editor->document()->setModified(false);
    editor->setFilePath(path);
    updateTabTitle(editor);
    m_tabs->setCurrentWidget(editor);
    updateWindowState();
    updateStatus();
    editor->setFocus();
    return true;
}

bool MainWindow::writeFile(CodeEditor *editor, const QString &path)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, QStringLiteral("Enregistrement impossible"), file.errorString());
        return false;
    }
    QTextStream output(&file);
    output.setEncoding(QStringConverter::Utf8);
    output << editor->toPlainText();
    output.flush();
    if (output.status() != QTextStream::Ok || !file.commit()) {
        QMessageBox::critical(this, QStringLiteral("Enregistrement impossible"),
                              QStringLiteral("Échec de l'écriture du fichier."));
        return false;
    }

    editor->setFilePath(path);
    editor->document()->setModified(false);
    updateTabTitle(editor);
    updateWindowState();
    updateStatus();
    statusBar()->showMessage(QStringLiteral("Enregistré : %1").arg(editor->displayName()), 2500);
    return true;
}

bool MainWindow::saveEditor(CodeEditor *editor)
{
    if (editor->filePath().isEmpty())
        return saveEditorAs(editor);
    return writeFile(editor, editor->filePath());
}

bool MainWindow::saveEditorAs(CodeEditor *editor)
{
    const QString suggested = editor->filePath().isEmpty()
                                  ? QStringLiteral("sans_titre.cpp")
                                  : editor->filePath();
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Enregistrer sous"), suggested,
        QStringLiteral("Fichiers C++ et texte (*.cpp *.cc *.cxx *.h *.hpp *.txt);;Tous les fichiers (*)"));
    if (path.isEmpty())
        return false;
    return writeFile(editor, path);
}

bool MainWindow::saveFile()
{
    CodeEditor *editor = currentEditor();
    return editor && saveEditor(editor);
}

bool MainWindow::saveFileAs()
{
    CodeEditor *editor = currentEditor();
    return editor && saveEditorAs(editor);
}

bool MainWindow::maybeSave(CodeEditor *editor)
{
    if (!editor->document()->isModified())
        return true;

    m_tabs->setCurrentWidget(editor);
    QMessageBox box(this);
    box.setIcon(QMessageBox::Warning);
    box.setWindowTitle(QStringLiteral("Modifications non enregistrées"));
    box.setText(QStringLiteral("Enregistrer les modifications de « %1 » ?").arg(editor->displayName()));
    box.setInformativeText(QStringLiteral("Si vous ne les enregistrez pas, elles seront perdues."));
    box.setStandardButtons(QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
    box.setDefaultButton(QMessageBox::Save);
    box.button(QMessageBox::Save)->setText(QStringLiteral("Enregistrer"));
    box.button(QMessageBox::Discard)->setText(QStringLiteral("Ne pas enregistrer"));
    box.button(QMessageBox::Cancel)->setText(QStringLiteral("Annuler"));

    const int answer = box.exec();
    if (answer == QMessageBox::Save)
        return saveEditor(editor);
    return answer == QMessageBox::Discard;
}

bool MainWindow::closeTab(int index)
{
    CodeEditor *editor = editorAt(index);
    if (!editor || !maybeSave(editor))
        return false;

    m_tabs->removeTab(m_tabs->indexOf(editor));
    editor->deleteLater();
    if (m_tabs->count() == 0)
        newFile();
    return true;
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    for (int i = 0; i < m_tabs->count(); ++i) {
        if (!maybeSave(editorAt(i))) {
            event->ignore();
            return;
        }
    }
    event->accept();
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_tabs && (event->type() == QEvent::Resize || event->type() == QEvent::Show))
        positionSearchBar();
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::positionSearchBar()
{
    if (!m_searchBar)
        return;
    m_searchBar->adjustSize();
    const int top = m_tabs->tabBar()->height() + 10;
    const int right = 26;
    const int width = qMin(m_searchBar->width(), m_tabs->width() - 40);
    m_searchBar->setGeometry(m_tabs->width() - width - right, top, width,
                             m_searchBar->sizeHint().height());
    m_searchBar->raise();
}

void MainWindow::showSearchBar(bool focusReplacement)
{
    if (CodeEditor *editor = currentEditor()) {
        const QString selected = editor->textCursor().selectedText();
        if (!selected.isEmpty() && !selected.contains(QChar::ParagraphSeparator))
            m_searchBar->setSearchText(selected);
    }
    positionSearchBar();
    m_searchBar->show();
    m_searchBar->raise();
    updateMatchInfo();
    if (focusReplacement)
        m_searchBar->focusReplacement();
    else
        m_searchBar->focusSearch();
}

void MainWindow::updateMatchInfo()
{
    CodeEditor *editor = currentEditor();
    const QString text = m_searchBar->searchText();
    if (!editor || text.isEmpty()) {
        m_searchBar->setMatchInfo(QString(), false);
        return;
    }
    const int count = editor->countMatches(text, m_searchBar->caseSensitive());
    if (count == 0)
        m_searchBar->setMatchInfo(QStringLiteral("Aucun résultat"), true);
    else
        m_searchBar->setMatchInfo(count == 1 ? QStringLiteral("1 résultat")
                                             : QStringLiteral("%1 résultats").arg(count),
                                  false);
}

void MainWindow::updateTabTitle(CodeEditor *editor)
{
    const int index = m_tabs->indexOf(editor);
    if (index < 0)
        return;
    const bool modified = editor->document()->isModified();
    m_tabs->setTabText(index, editor->displayName() + (modified ? QStringLiteral("  ●") : QString()));
    m_tabs->setTabToolTip(index, editor->filePath().isEmpty() ? QStringLiteral("Document non enregistré")
                                                              : editor->filePath());
}

void MainWindow::updateWindowState()
{
    CodeEditor *editor = currentEditor();
    if (!editor)
        return;
    setWindowTitle(QStringLiteral("%1[*] - UIT-Pad").arg(editor->displayName()));
    setWindowModified(editor->document()->isModified());
    setWindowFilePath(editor->filePath());
}

void MainWindow::updateStatus()
{
    CodeEditor *editor = currentEditor();
    if (!editor)
        return;

    const QTextCursor cursor = editor->textCursor();
    m_positionLabel->setText(QStringLiteral("Ligne %1, colonne %2")
                                 .arg(cursor.blockNumber() + 1)
                                 .arg(cursor.positionInBlock() + 1));

    const int cursors = editor->cursorCount();
    const int selected = cursor.selectedText().size();
    if (cursors > 1)
        m_cursorsLabel->setText(QStringLiteral("%1 curseurs").arg(cursors));
    else if (selected > 0)
        m_cursorsLabel->setText(QStringLiteral("%1 caractère(s) sélectionné(s)").arg(selected));
    else
        m_cursorsLabel->clear();

    const bool modified = editor->document()->isModified();
    m_saveStateLabel->setText(modified ? QStringLiteral("● Modifié") : QStringLiteral("✓ Enregistré"));
    m_saveStateLabel->setProperty("modified", modified);
    m_saveStateLabel->style()->unpolish(m_saveStateLabel);
    m_saveStateLabel->style()->polish(m_saveStateLabel);
}

void MainWindow::applyEditorTheme(CodeEditor *editor)
{
    editor->setTheme(editorTheme(m_darkTheme));
}

bool MainWindow::isDarkTheme() const
{
    return m_darkTheme;
}

void MainWindow::setTheme(bool dark)
{
    m_darkTheme = dark;
    if (m_themeAction && m_themeAction->isChecked() != dark) {
        const QSignalBlocker blocker(m_themeAction);
        m_themeAction->setChecked(dark);
    }
    if (m_themeButton)
        m_themeButton->setText(dark ? QStringLiteral("Thème clair") : QStringLiteral("Thème sombre"));

    const UiTheme theme = uiTheme(dark);
    qApp->setPalette(paletteFor(theme));
    setStyleSheet(styleSheetFor(theme));

    for (int i = 0; i < m_tabs->count(); ++i)
        applyEditorTheme(editorAt(i));
    updateStatus();
}
