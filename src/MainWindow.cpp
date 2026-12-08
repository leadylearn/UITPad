#include "MainWindow.h"

#include "CodeEditor.h"
#include "SearchReplaceBar.h"

#include <QAction>
#include <QCloseEvent>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QSignalBlocker>
#include <QStatusBar>
#include <QStyle>
#include <QTabBar>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextStream>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>
#include <QStringConverter>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      m_editor(new CodeEditor(this)),
      m_searchBar(new SearchReplaceBar(this)),
      m_statusLabel(new QLabel(this)),
      m_savedLabel(new QLabel(this)),
      m_pathLabel(new QLabel(this)),
      m_documentNameLabel(nullptr),
      m_tabs(new QTabBar(this)),
      m_menuBar(new QMenuBar(this)),
      m_themeAction(nullptr),
      m_currentPath(),
      m_darkTheme(true)
{
    resize(1280, 820);
    setMinimumSize(820, 560);
    setWindowTitle(QStringLiteral("UIT-Pad"));
    QMainWindow::menuBar()->hide();

    createEditorPanel();
    createMenus();

    statusBar()->addWidget(m_statusLabel, 1);
    statusBar()->show();

    connect(m_editor, &QPlainTextEdit::cursorPositionChanged,
            this, &MainWindow::updateStatus);
    connect(m_editor->document(), &QTextDocument::modificationChanged,
            this, [this]() {
                updateTitle();
                updateStatus();
            });
    connect(m_editor, &QPlainTextEdit::textChanged,
            this, [this]() {
                updateTitle();
                updateStatus();
            });

    connect(m_searchBar, &SearchReplaceBar::findNextRequested,
            this, [this](const QString &text, bool caseSensitive) {
                statusBar()->showMessage(
                    m_editor->findNext(text, caseSensitive)
                        ? QStringLiteral("Occurrence suivante trouvée")
                        : QStringLiteral("Introuvable"),
                    2500);
            });
    connect(m_searchBar, &SearchReplaceBar::findPreviousRequested,
            this, [this](const QString &text, bool caseSensitive) {
                statusBar()->showMessage(
                    m_editor->findPrevious(text, caseSensitive)
                        ? QStringLiteral("Occurrence précédente trouvée")
                        : QStringLiteral("Introuvable"),
                    2500);
            });
    connect(m_searchBar, &SearchReplaceBar::replaceRequested,
            this, [this](const QString &search, const QString &replacement,
                         bool caseSensitive) {
                statusBar()->showMessage(
                    m_editor->replaceCurrent(search, replacement, caseSensitive)
                        ? QStringLiteral("Occurrence remplacée")
                        : QStringLiteral("Introuvable"),
                    2500);
            });
    connect(m_searchBar, &SearchReplaceBar::replaceAllRequested,
            this, [this](const QString &search, const QString &replacement,
                         bool caseSensitive) {
                const int count = m_editor->replaceAll(search, replacement, caseSensitive);
                statusBar()->showMessage(
                    QStringLiteral("%1 remplacement(s)").arg(count), 3000);
            });
    connect(m_searchBar, &SearchReplaceBar::closeRequested, this, [this]() {
        m_searchBar->hide();
        m_editor->setFocus();
    });

    setTheme(true);
    updateTitle();
    updateStatus();
}

void MainWindow::createEditorPanel()
{
    auto *central = new QWidget(this);
    central->setObjectName(QStringLiteral("appSurface"));
    auto *layout = new QVBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    auto *header = new QWidget(central);
    header->setObjectName(QStringLiteral("appHeader"));
    auto *headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(22, 8, 20, 8);
    headerLayout->setSpacing(12);

    auto *brandIcon = new QLabel(QStringLiteral("</>"), header);
    brandIcon->setObjectName(QStringLiteral("brandIcon"));
    brandIcon->setAlignment(Qt::AlignCenter);
    brandIcon->setFixedSize(38, 38);
    auto *brandName = new QLabel(QStringLiteral("UIT-Pad"), header);
    brandName->setObjectName(QStringLiteral("brandName"));
    headerLayout->addWidget(brandIcon);
    headerLayout->addWidget(brandName);
    headerLayout->addStretch();

    m_pathLabel->setObjectName(QStringLiteral("breadcrumb"));
    m_pathLabel->setAlignment(Qt::AlignCenter);
    m_pathLabel->setMinimumWidth(310);
    headerLayout->addWidget(m_pathLabel);
    headerLayout->addStretch();

    m_savedLabel->setObjectName(QStringLiteral("savedLabel"));
    headerLayout->addWidget(m_savedLabel);

    auto *themeButton = new QToolButton(header);
    themeButton->setObjectName(QStringLiteral("headerButton"));
    themeButton->setText(QStringLiteral("☼"));
    themeButton->setToolTip(QStringLiteral("Changer de thème"));
    themeButton->setFixedSize(36, 36);
    connect(themeButton, &QToolButton::clicked, this, &MainWindow::toggleTheme);
    headerLayout->addWidget(themeButton);

    auto *fullscreenButton = new QToolButton(header);
    fullscreenButton->setObjectName(QStringLiteral("headerButton"));
    fullscreenButton->setText(QStringLiteral("⛶"));
    fullscreenButton->setToolTip(QStringLiteral("Plein écran"));
    fullscreenButton->setFixedSize(36, 36);
    connect(fullscreenButton, &QToolButton::clicked, this, [this]() {
        isFullScreen() ? showNormal() : showFullScreen();
    });
    headerLayout->addWidget(fullscreenButton);

    auto *avatar = new QLabel(QStringLiteral("N"), header);
    avatar->setObjectName(QStringLiteral("avatar"));
    avatar->setAlignment(Qt::AlignCenter);
    avatar->setFixedSize(34, 34);
    headerLayout->addWidget(avatar);
    layout->addWidget(header);

    m_menuBar->setObjectName(QStringLiteral("appMenuBar"));
    layout->addWidget(m_menuBar);

    m_searchBar->setMaximumWidth(760);
    layout->addWidget(m_searchBar, 0, Qt::AlignHCenter);
    m_searchBar->hide();

    auto *tabsRow = new QWidget(central);
    tabsRow->setObjectName(QStringLiteral("tabsRow"));
    auto *tabsLayout = new QHBoxLayout(tabsRow);
    tabsLayout->setContentsMargins(22, 8, 22, 0);
    tabsLayout->setSpacing(6);

    m_tabs->setObjectName(QStringLiteral("documentTabs"));
    m_tabs->setTabsClosable(true);
    m_tabs->setExpanding(false);
    m_tabs->setMovable(false);
    m_tabs->addTab(QStringLiteral("Sans titre"));
    connect(m_tabs, &QTabBar::tabCloseRequested, this, [this](int index) {
        if (index == m_tabs->currentIndex())
            newFile();
    });
    tabsLayout->addWidget(m_tabs);

    auto *newTabButton = new QToolButton(tabsRow);
    newTabButton->setObjectName(QStringLiteral("newTabButton"));
    newTabButton->setText(QStringLiteral("+"));
    newTabButton->setToolTip(QStringLiteral("Nouveau document"));
    connect(newTabButton, &QToolButton::clicked, this, &MainWindow::newFile);
    tabsLayout->addWidget(newTabButton);
    tabsLayout->addStretch();
    layout->addWidget(tabsRow);

    auto *documentHeader = new QWidget(central);
    documentHeader->setObjectName(QStringLiteral("documentHeader"));
    auto *documentHeaderLayout = new QHBoxLayout(documentHeader);
    documentHeaderLayout->setContentsMargins(30, 8, 24, 8);
    auto *documentLabel = new QLabel(QStringLiteral("Document"), documentHeader);
    documentLabel->setObjectName(QStringLiteral("mutedLabel"));
    documentHeaderLayout->addWidget(documentLabel);
    auto *separator = new QLabel(QStringLiteral("›"), documentHeader);
    separator->setObjectName(QStringLiteral("mutedLabel"));
    documentHeaderLayout->addWidget(separator);
    m_documentNameLabel = new QLabel(QStringLiteral("Sans titre"), documentHeader);
    m_documentNameLabel->setObjectName(QStringLiteral("documentName"));
    documentHeaderLayout->addWidget(m_documentNameLabel);
    auto *fileType = new QLabel(QStringLiteral("TEXTE C++"), documentHeader);
    fileType->setObjectName(QStringLiteral("fileTypeBadge"));
    documentHeaderLayout->addWidget(fileType);
    documentHeaderLayout->addStretch();
    auto *keyboardHint = new QLabel(QStringLiteral("Ctrl+D  Sélection multiple"), documentHeader);
    keyboardHint->setObjectName(QStringLiteral("mutedLabel"));
    documentHeaderLayout->addWidget(keyboardHint);
    layout->addWidget(documentHeader);

    m_editor->setObjectName(QStringLiteral("codeEditor"));
    m_editor->setPlaceholderText(QStringLiteral("Écrivez votre texte ici…"));
    layout->addWidget(m_editor, 1);
    setCentralWidget(central);
}

void MainWindow::createMenus()
{
    QMenu *fileMenu = m_menuBar->addMenu(QStringLiteral("&Fichier"));
    QAction *newAction = fileMenu->addAction(
        style()->standardIcon(QStyle::SP_FileIcon), QStringLiteral("Nouveau"));
    newAction->setShortcut(QKeySequence::New);
    connect(newAction, &QAction::triggered, this, &MainWindow::newFile);

    QAction *openAction = fileMenu->addAction(
        style()->standardIcon(QStyle::SP_DirOpenIcon), QStringLiteral("Ouvrir…"));
    openAction->setShortcut(QKeySequence::Open);
    connect(openAction, &QAction::triggered, this, &MainWindow::openFile);

    fileMenu->addSeparator();
    QAction *saveAction = fileMenu->addAction(
        style()->standardIcon(QStyle::SP_DialogSaveButton), QStringLiteral("Enregistrer"));
    saveAction->setShortcut(QKeySequence::Save);
    connect(saveAction, &QAction::triggered, this, &MainWindow::saveFile);

    QAction *saveAsAction = fileMenu->addAction(QStringLiteral("Enregistrer sous…"));
    saveAsAction->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S));
    connect(saveAsAction, &QAction::triggered, this, &MainWindow::saveFileAs);

    fileMenu->addSeparator();
    QAction *quitAction = fileMenu->addAction(QStringLiteral("Quitter"));
    quitAction->setShortcut(QKeySequence::Quit);
    connect(quitAction, &QAction::triggered, this, &QWidget::close);

    QMenu *editMenu = m_menuBar->addMenu(QStringLiteral("&Édition"));
    QAction *undoAction = editMenu->addAction(
        style()->standardIcon(QStyle::SP_ArrowBack), QStringLiteral("Annuler"));
    undoAction->setShortcut(QKeySequence::Undo);
    connect(undoAction, &QAction::triggered, m_editor, &QPlainTextEdit::undo);

    QAction *redoAction = editMenu->addAction(
        style()->standardIcon(QStyle::SP_ArrowForward), QStringLiteral("Rétablir"));
    redoAction->setShortcut(QKeySequence::Redo);
    connect(redoAction, &QAction::triggered, m_editor, &QPlainTextEdit::redo);

    editMenu->addSeparator();
    QAction *cutAction = editMenu->addAction(QStringLiteral("Couper"));
    cutAction->setShortcut(QKeySequence::Cut);
    connect(cutAction, &QAction::triggered, m_editor, &QPlainTextEdit::cut);

    QAction *copyAction = editMenu->addAction(QStringLiteral("Copier"));
    copyAction->setShortcut(QKeySequence::Copy);
    connect(copyAction, &QAction::triggered, m_editor, &QPlainTextEdit::copy);

    QAction *pasteAction = editMenu->addAction(QStringLiteral("Coller"));
    pasteAction->setShortcut(QKeySequence::Paste);
    connect(pasteAction, &QAction::triggered, m_editor, &QPlainTextEdit::paste);

    QAction *selectAllAction = editMenu->addAction(QStringLiteral("Tout sélectionner"));
    selectAllAction->setShortcut(QKeySequence::SelectAll);
    connect(selectAllAction, &QAction::triggered, m_editor, &QPlainTextEdit::selectAll);

    editMenu->addSeparator();
    QAction *findAction = editMenu->addAction(
        style()->standardIcon(QStyle::SP_FileDialogContentsView),
        QStringLiteral("Rechercher…"));
    findAction->setShortcut(QKeySequence::Find);
    connect(findAction, &QAction::triggered, this, [this]() {
        showSearchBar(false);
    });

    QAction *replaceAction = editMenu->addAction(
        style()->standardIcon(QStyle::SP_BrowserReload),
        QStringLiteral("Remplacer…"));
    replaceAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_H));
    connect(replaceAction, &QAction::triggered, this, [this]() {
        showSearchBar(true);
    });

    QMenu *viewMenu = m_menuBar->addMenu(QStringLiteral("&Affichage"));
    m_themeAction = viewMenu->addAction(QStringLiteral("Thème sombre"));
    m_themeAction->setCheckable(true);
    m_themeAction->setChecked(m_darkTheme);
    connect(m_themeAction, &QAction::toggled, this, &MainWindow::setTheme);

    QMenu *helpMenu = m_menuBar->addMenu(QStringLiteral("&Aide"));
    QAction *aboutAction = helpMenu->addAction(QStringLiteral("À propos de UIT-Pad"));
    connect(aboutAction, &QAction::triggered, this, [this]() {
        QMessageBox::about(
            this, QStringLiteral("À propos de UIT-Pad"),
            QStringLiteral("Éditeur de texte C++ réalisé avec Qt Widgets."));
    });

}

void MainWindow::showSearchBar(bool focusReplacement)
{
    m_searchBar->show();
    if (focusReplacement)
        m_searchBar->focusReplacement();
    else
        m_searchBar->focusSearch();
}

void MainWindow::toggleTheme()
{
    setTheme(!m_darkTheme);
}

void MainWindow::newFile()
{
    if (!maybeSave())
        return;

    m_editor->clearAdditionalSelections();
    m_editor->clear();
    m_editor->document()->setModified(false);
    m_currentPath.clear();
    updateTitle();
    updateStatus();
    m_editor->setFocus();
}

void MainWindow::openFile()
{
    if (!maybeSave())
        return;

    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("Ouvrir un fichier"), QString(),
        QStringLiteral("Fichiers C++ et texte (*.cpp *.h *.hpp *.txt);;Tous les fichiers (*)"));
    if (path.isEmpty())
        return;

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::critical(this, QStringLiteral("Ouverture impossible"),
                              file.errorString());
        return;
    }

    QTextStream input(&file);
    input.setEncoding(QStringConverter::Utf8);
    m_editor->clearAdditionalSelections();
    m_editor->setPlainText(input.readAll());
    file.close();

    m_editor->document()->setModified(false);
    m_currentPath = path;
    updateTitle();
    updateStatus();
    m_editor->setFocus();
}

bool MainWindow::saveFile()
{
    if (m_currentPath.isEmpty())
        return saveFileAs();

    QFile file(m_currentPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, QStringLiteral("Enregistrement impossible"),
                              file.errorString());
        return false;
    }

    QTextStream output(&file);
    output.setEncoding(QStringConverter::Utf8);
    output << m_editor->toPlainText();
    output.flush();
    if (output.status() != QTextStream::Ok) {
        QMessageBox::critical(this, QStringLiteral("Enregistrement impossible"),
                              QStringLiteral("Échec de l'écriture du fichier."));
        return false;
    }

    m_editor->document()->setModified(false);
    updateTitle();
    updateStatus();
    statusBar()->showMessage(QStringLiteral("Fichier enregistré"), 2500);
    return true;
}

bool MainWindow::saveFileAs()
{
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Enregistrer sous"), m_currentPath,
        QStringLiteral("Fichiers C++ et texte (*.cpp *.h *.hpp *.txt);;Tous les fichiers (*)"));
    if (path.isEmpty())
        return false;

    const QString previousPath = m_currentPath;
    m_currentPath = path;
    if (!saveFile()) {
        m_currentPath = previousPath;
        updateTitle();
        updateStatus();
        return false;
    }
    return true;
}

bool MainWindow::maybeSave()
{
    if (!m_editor->document()->isModified())
        return true;

    const QMessageBox::StandardButton answer = QMessageBox::warning(
        this, QStringLiteral("Modifications non enregistrées"),
        QStringLiteral("Le document a été modifié. Voulez-vous l'enregistrer ?"),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
        QMessageBox::Save);

    if (answer == QMessageBox::Save)
        return saveFile();
    return answer == QMessageBox::Discard;
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (maybeSave())
        event->accept();
    else
        event->ignore();
}

void MainWindow::setTheme(bool dark)
{
    m_darkTheme = dark;
    if (m_themeAction && m_themeAction->isChecked() != dark) {
        const QSignalBlocker blocker(m_themeAction);
        m_themeAction->setChecked(dark);
    }
    m_editor->setDarkTheme(dark);

    if (dark) {
        setStyleSheet(QStringLiteral(
            "QMainWindow, #appSurface { background: #111820; color: #e6edf7; }"
            "#appHeader { background: #18212b; border-bottom: 1px solid #2b3744; }"
            "#brandIcon { background: #d88945; color: white; border-radius: 10px;"
            " font: 700 14px Consolas; }"
            "#brandName { color: #edf3fa; font: 700 18px 'Segoe UI'; }"
            "#breadcrumb { color: #c2cede; background: #1b2632;"
            " border: 1px solid #2c3948; border-radius: 8px; padding: 8px 18px;"
            " font: 12px 'Segoe UI'; }"
            "#savedLabel, #mutedLabel { color: #91a1b4; font: 11px 'Segoe UI'; }"
            "#savedLabel { color: #86c89c; }"
            "#avatar { background: #3a3028; color: #efb16e; border-radius: 17px;"
            " font: 700 13px 'Segoe UI'; }"
            "#headerButton, #newTabButton { color: #bdc9d8; background: transparent;"
            " border: none; font-size: 18px; }"
            "#headerButton:hover, #newTabButton:hover { background: #263341; border-radius: 5px; }"
            "#appMenuBar, #editorToolbar { background: #18212b; color: #d6e0ed;"
            " border: none; border-bottom: 1px solid #2b3744; }"
            "QMenuBar::item { padding: 8px 12px; background: transparent; }"
            "QMenuBar::item:selected, QMenu::item:selected { background: #2a3949; }"
            "QMenu { background: #1b2632; color: #e6edf7; border: 1px solid #344252; }"
            "QMenu::item { padding: 6px 24px; }"
            "QToolButton { color: #b8c5d5; padding: 5px 8px; }"
            "QToolButton:hover { color: #ffffff; background: #2a3949; border-radius: 4px; }"
            "#tabsRow, #documentHeader { background: #111820; border-bottom: 1px solid #2b3744; }"
            "QTabBar::tab { background: #18212b; color: #aebccd; padding: 10px 18px;"
            " border-top: 2px solid transparent; border-right: 1px solid #2b3744; }"
            "QTabBar::tab:selected { color: #f0f5fb; border-top: 2px solid #e29a53;"
            " background: #1b2632; }"
            "#documentName { color: #e6edf7; font: 12px 'Segoe UI'; }"
            "#fileTypeBadge { color: #91b9ec; background: #202f40; border-radius: 5px;"
            " padding: 4px 8px; font: 10px 'Segoe UI'; }"
            "QPlainTextEdit#codeEditor { background: #111820; color: #e6edf7;"
            " border: none; padding: 18px; selection-background-color: #2b4a70;"
            " font-family: Consolas, monospace; font-size: 14px; }"
            "#searchReplaceBar { background: #1b2632; border: 1px solid #344252;"
            " border-radius: 8px; }"
            "QLineEdit { background: #18212b; color: #edf3fa; border: 1px solid #344252;"
            " border-radius: 5px; padding: 7px; }"
            "QPushButton { background: #293747; color: #e6edf7; border: 1px solid #3c4b5c;"
            " border-radius: 5px; padding: 7px 12px; }"
            "QCheckBox, QStatusBar, QStatusBar QLabel { color: #aebccd; }"
            "QStatusBar { background: #18212b; border-top: 1px solid #2b3744; }"));
    } else {
        setStyleSheet(QStringLiteral(
            "QMainWindow, #appSurface { background: #f3f5f8; color: #263342; }"
            "#appHeader { background: #ffffff; border-bottom: 1px solid #dce2e9; }"
            "#brandIcon { background: #d88945; color: white; border-radius: 10px;"
            " font: 700 14px Consolas; }"
            "#brandName { color: #243142; font: 700 18px 'Segoe UI'; }"
            "#breadcrumb { color: #44546a; background: #f7f9fb;"
            " border: 1px solid #dce2e9; border-radius: 8px; padding: 8px 18px;"
            " font: 12px 'Segoe UI'; }"
            "#savedLabel, #mutedLabel { color: #6c7b8d; font: 11px 'Segoe UI'; }"
            "#savedLabel { color: #3b8054; }"
            "#avatar { background: #f4e5d6; color: #a45e25; border-radius: 17px;"
            " font: 700 13px 'Segoe UI'; }"
            "#headerButton, #newTabButton { color: #536477; background: transparent;"
            " border: none; font-size: 18px; }"
            "#headerButton:hover, #newTabButton:hover { background: #e7edf4; border-radius: 5px; }"
            "#appMenuBar, #editorToolbar { background: #ffffff; color: #344356;"
            " border: none; border-bottom: 1px solid #dce2e9; }"
            "QMenuBar::item { padding: 8px 12px; background: transparent; }"
            "QMenuBar::item:selected, QMenu::item:selected { background: #e7edf4; }"
            "QMenu { background: #ffffff; color: #263342; border: 1px solid #d4dce5; }"
            "QMenu::item { padding: 6px 24px; }"
            "QToolButton { color: #536477; padding: 5px 8px; }"
            "QToolButton:hover { color: #203047; background: #e7edf4; border-radius: 4px; }"
            "#tabsRow, #documentHeader { background: #f3f5f8; border-bottom: 1px solid #dce2e9; }"
            "QTabBar::tab { background: #e9edf2; color: #59697c; padding: 10px 18px;"
            " border-top: 2px solid transparent; border-right: 1px solid #dce2e9; }"
            "QTabBar::tab:selected { color: #263342; border-top: 2px solid #d88945;"
            " background: #ffffff; }"
            "#documentName { color: #263342; font: 12px 'Segoe UI'; }"
            "#fileTypeBadge { color: #345b83; background: #e1eaf4; border-radius: 5px;"
            " padding: 4px 8px; font: 10px 'Segoe UI'; }"
            "QPlainTextEdit#codeEditor { background: #ffffff; color: #263342;"
            " border: none; padding: 18px; selection-background-color: #c9dbee;"
            " font-family: Consolas, monospace; font-size: 14px; }"
            "#searchReplaceBar { background: #ffffff; border: 1px solid #d4dce5;"
            " border-radius: 8px; }"
            "QLineEdit { background: #ffffff; color: #263342; border: 1px solid #cbd4df;"
            " border-radius: 5px; padding: 7px; }"
            "QPushButton { background: #edf1f5; color: #263342; border: 1px solid #cbd4df;"
            " border-radius: 5px; padding: 7px 12px; }"
            "QCheckBox, QStatusBar, QStatusBar QLabel { color: #536477; }"
            "QStatusBar { background: #ffffff; border-top: 1px solid #dce2e9; }"));
    }
}

void MainWindow::updateTitle()
{
    const QString fileName = m_currentPath.isEmpty()
                                 ? QStringLiteral("Sans titre")
                                 : QFileInfo(m_currentPath).fileName();
    const QString marker = m_editor->document()->isModified()
                               ? QStringLiteral("* ")
                               : QString();
    setWindowTitle(QStringLiteral("%1%2 — UIT-Pad").arg(marker, fileName));
    updateDocumentLabels();
}

void MainWindow::updateStatus()
{
    const QTextCursor cursor = m_editor->textCursor();
    const QString fileName = m_currentPath.isEmpty()
                                 ? QStringLiteral("Sans titre")
                                 : QFileInfo(m_currentPath).fileName();
    m_statusLabel->setText(
        QStringLiteral("%1 | Ligne %2, colonne %3")
            .arg(fileName)
            .arg(cursor.blockNumber() + 1)
            .arg(cursor.positionInBlock() + 1));
    updateDocumentLabels();
}

void MainWindow::updateDocumentLabels()
{
    const QString fileName = m_currentPath.isEmpty()
                                 ? QStringLiteral("Sans titre")
                                 : QFileInfo(m_currentPath).fileName();
    const QString folderName = m_currentPath.isEmpty()
                                   ? QStringLiteral("src")
                                   : QFileInfo(m_currentPath).dir().dirName();
    const bool modified = m_editor->document()->isModified();
    m_documentNameLabel->setText(fileName);
    m_pathLabel->setText(
        QStringLiteral("●  uitpad   ›   %1   ›   %2").arg(folderName, fileName));
    m_savedLabel->setText(modified
                              ? QStringLiteral("●  1 modification non enregistrée")
                              : QStringLiteral("●  Enregistré"));
    m_tabs->setTabText(0, fileName + (modified ? QStringLiteral("  ●") : QString()));
}
