#include "MainWindow.h"

#include "CodeEditor.h"
#include "SearchReplaceBar.h"

#include <QAbstractFileIconProvider>
#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QDir>
#include <QEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeySequence>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPalette>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QSettings>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QStatusBar>
#include <QStringConverter>
#include <QStyle>
#include <QTabBar>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextStream>
#include <QToolButton>
#include <QTreeView>
#include <QVBoxLayout>
#include <QWidget>
#include <functional>

namespace {

struct UiTheme
{
    QString activity;
    QString sidebar;
    QString chrome;
    QString surface;
    QString panel;
    QString raised;
    QString border;
    QString text;
    QString muted;
    QString faint;
    QString accent;
    QString accentText;
    QString hover;
    QString selectedRow;
    QString danger;
    QString status;
    QString statusText;
};

UiTheme uiTheme(bool dark)
{
    UiTheme t;
    if (dark) {
        t.activity = QStringLiteral("#0C0E12");
        t.sidebar = QStringLiteral("#12151B");
        t.chrome = QStringLiteral("#12151B");
        t.surface = QStringLiteral("#16191F");
        t.panel = QStringLiteral("#1B1F27");
        t.raised = QStringLiteral("#222733");
        t.border = QStringLiteral("#232833");
        t.text = QStringLiteral("#E6E9EF");
        t.muted = QStringLiteral("#8B93A3");
        t.faint = QStringLiteral("#5C6475");
        t.accent = QStringLiteral("#F0A04B");
        t.accentText = QStringLiteral("#1A1206");
        t.hover = QStringLiteral("#1F242E");
        t.selectedRow = QStringLiteral("#232B3A");
        t.danger = QStringLiteral("#F87171");
        t.status = QStringLiteral("#F0A04B");
        t.statusText = QStringLiteral("#1A1206");
    } else {
        t.activity = QStringLiteral("#E9ECF0");
        t.sidebar = QStringLiteral("#F5F6F8");
        t.chrome = QStringLiteral("#F5F6F8");
        t.surface = QStringLiteral("#FFFFFF");
        t.panel = QStringLiteral("#FFFFFF");
        t.raised = QStringLiteral("#F3F4F7");
        t.border = QStringLiteral("#E1E4EA");
        t.text = QStringLiteral("#1F2430");
        t.muted = QStringLiteral("#6B7280");
        t.faint = QStringLiteral("#9AA1AE");
        t.accent = QStringLiteral("#D9782A");
        t.accentText = QStringLiteral("#FFFFFF");
        t.hover = QStringLiteral("#E8EBF0");
        t.selectedRow = QStringLiteral("#E2E8F2");
        t.danger = QStringLiteral("#DC2626");
        t.status = QStringLiteral("#D9782A");
        t.statusText = QStringLiteral("#FFFFFF");
    }
    return t;
}

EditorTheme editorTheme(bool dark)
{
    EditorTheme theme;
    theme.dark = dark;
    if (dark) {
        theme.background = QColor("#16191F");
        theme.text = QColor("#E6E9EF");
        theme.currentLine = QColor("#1C2028");
        theme.selection = QColor("#2D4F7C");
        theme.gutterBackground = QColor("#16191F");
        theme.gutterText = QColor("#465063");
        theme.gutterCurrentText = QColor("#D2D7E0");
        theme.caret = QColor("#F0A04B");
        theme.bracketMatch = QColor("#3A4356");
        theme.wordHighlight = QColor("#28303E");
    } else {
        theme.background = QColor("#FFFFFF");
        theme.text = QColor("#1F2430");
        theme.currentLine = QColor("#F6F8FB");
        theme.selection = QColor("#CFE0FA");
        theme.gutterBackground = QColor("#FFFFFF");
        theme.gutterText = QColor("#B7BDC8");
        theme.gutterCurrentText = QColor("#3B4252");
        theme.caret = QColor("#D9782A");
        theme.bracketMatch = QColor("#DCE3EE");
        theme.wordHighlight = QColor("#EEF1F6");
    }
    return theme;
}

QString styleSheetFor(const UiTheme &t)
{
    QString css = QStringLiteral(R"(
QMainWindow, #centralSurface { background: %surface%; }
QMenuBar { background: %activity%; color: %text%; border-bottom: 1px solid %border%; padding: 2px 6px; }
QMenuBar::item { background: transparent; padding: 5px 10px; border-radius: 5px; }
QMenuBar::item:selected { background: %hover%; }
QMenu { background: %panel%; color: %text%; border: 1px solid %border%; padding: 6px; }
QMenu::item { padding: 6px 30px 6px 14px; border-radius: 5px; }
QMenu::item:selected { background: %hover%; }
QMenu::separator { height: 1px; background: %border%; margin: 5px 8px; }
QSplitter::handle { background: %border%; }

#activityBar { background: %activity%; border-right: 1px solid %border%; }
#activityBrand { color: %accent%; font-weight: 800; font-size: 13px; }
#activityButton { background: transparent; border: none; border-left: 2px solid transparent; border-radius: 0px; }
#activityButton:hover { background: %hover%; }
#activityButton:checked { border-left: 2px solid %accent%; background: %hover%; }

#sidebar { background: %sidebar%; }
#sidebarTitle { color: %muted%; font-size: 11px; font-weight: 700; letter-spacing: 1px; }
#folderLabel { color: %text%; font-weight: 600; font-size: 12px; }
#sidebarHint { color: %muted%; font-size: 12px; }
#sidebarIconButton { background: transparent; border: none; border-radius: 5px; }
#sidebarIconButton:hover { background: %hover%; }
#primaryButton { background: %accent%; color: %accentText%; border: none; border-radius: 6px; padding: 7px 14px; font-weight: 600; }
QTreeView { background: %sidebar%; color: %text%; border: none; outline: 0; font-size: 13px; show-decoration-selected: 1; }
QTreeView::item { padding: 3px 2px; border: none; }
QTreeView::item:hover { background: %hover%; }
QTreeView::item:selected { background: %selectedRow%; color: %text%; }

#tabStrip { background: %chrome%; border-bottom: 1px solid %border%; }
QTabBar { background: transparent; }
QTabBar::tab { background: transparent; color: %muted%; padding: 9px 12px 9px 12px; margin: 0px; border: none; border-right: 1px solid %border%; border-top: 2px solid transparent; min-width: 80px; }
QTabBar::tab:hover { color: %text%; background: %hover%; }
QTabBar::tab:selected { color: %text%; background: %surface%; border-top: 2px solid %accent%; }
QTabBar::scroller { width: 22px; }
#tabCloseButton { background: transparent; border: none; border-radius: 4px; padding: 0px; }
#tabCloseButton:hover { background: %border%; }
#toolButton { background: transparent; border: none; border-radius: 6px; padding: 5px; }
#toolButton:hover { background: %hover%; }
#toolButton:pressed { background: %border%; }
#toolSeparator { background: %border%; }

#breadcrumbBar { background: %surface%; border-bottom: 1px solid %border%; }
#breadcrumb { color: %muted%; font-size: 12px; }
#languagePill { color: %muted%; background: %raised%; border: 1px solid %border%; border-radius: 9px; padding: 1px 9px; font-size: 11px; }

#welcomePage { background: %surface%; }
#welcomeTitle { color: %text%; font-size: 40px; font-weight: 800; }
#welcomeAccent { color: %accent%; font-size: 40px; font-weight: 800; }
#welcomeSubtitle { color: %muted%; font-size: 15px; }
#card { background: %panel%; border: 1px solid %border%; border-radius: 12px; }
#cardTitle { color: %text%; font-size: 13px; font-weight: 700; }
#welcomeAction { color: %text%; background: transparent; border: none; border-radius: 7px; padding: 8px 10px; text-align: left; font-size: 13px; }
#welcomeAction:hover { background: %hover%; color: %accent%; }
#recentPath { color: %faint%; font-size: 11px; }
#shortcutName { color: %text%; font-size: 13px; }
#kbd { color: %text%; background: %raised%; border: 1px solid %border%; border-bottom: 2px solid %border%; border-radius: 5px; padding: 2px 8px; font-size: 12px; }
#emptyHint { color: %faint%; font-size: 12px; }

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

QStatusBar { background: %status%; color: %statusText%; }
QStatusBar::item { border: none; }
QStatusBar QLabel { color: %statusText%; padding: 0px 9px; font-size: 12px; }
QScrollBar:vertical { background: transparent; width: 12px; margin: 0px; }
QScrollBar:horizontal { background: transparent; height: 12px; margin: 0px; }
QScrollBar::handle { background: %border%; border-radius: 4px; margin: 2px; min-height: 28px; min-width: 28px; }
QScrollBar::handle:hover { background: %faint%; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0px; height: 0px; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }
QToolTip { background: %panel%; color: %text%; border: 1px solid %border%; padding: 4px 6px; }
)");
    const QList<QPair<QString, QString>> values = {
        {QStringLiteral("%activity%"), t.activity}, {QStringLiteral("%sidebar%"), t.sidebar},
        {QStringLiteral("%chrome%"), t.chrome}, {QStringLiteral("%surface%"), t.surface},
        {QStringLiteral("%panel%"), t.panel}, {QStringLiteral("%raised%"), t.raised},
        {QStringLiteral("%border%"), t.border}, {QStringLiteral("%text%"), t.text},
        {QStringLiteral("%muted%"), t.muted}, {QStringLiteral("%faint%"), t.faint},
        {QStringLiteral("%accentText%"), t.accentText}, {QStringLiteral("%accent%"), t.accent},
        {QStringLiteral("%hover%"), t.hover}, {QStringLiteral("%selectedRow%"), t.selectedRow},
        {QStringLiteral("%danger%"), t.danger}, {QStringLiteral("%statusText%"), t.statusText},
        {QStringLiteral("%status%"), t.status}
    };
    for (const auto &value : values)
        css.replace(value.first, value.second);
    return css;
}

QPalette paletteFor(const UiTheme &t)
{
    QPalette pal;
    pal.setColor(QPalette::Window, QColor(t.surface));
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
    pal.setColor(QPalette::PlaceholderText, QColor(t.faint));
    pal.setColor(QPalette::Mid, QColor(t.border));
    return pal;
}

QString nativeKeys(const QKeySequence &sequence)
{
    return sequence.toString(QKeySequence::NativeText);
}

QKeySequence replaceShortcut()
{
#ifdef Q_OS_MACOS
    return QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_F);
#else
    return QKeySequence(Qt::CTRL | Qt::Key_H);
#endif
}

QString settingsPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation)
        + QStringLiteral("/uitpad.ini");
}

class ExplorerIconProvider : public QAbstractFileIconProvider
{
public:
    QIcon icon(const QFileInfo &info) const override
    {
        if (info.isDir())
            return makeIcon(IconKind::OpenFolder, QColor("#8B93A3"), 16);
        return fileTypeIcon(info.fileName());
    }

    QIcon icon(IconType type) const override
    {
        if (type == Folder || type == Drive)
            return makeIcon(IconKind::OpenFolder, QColor("#8B93A3"), 16);
        return fileTypeIcon(QString());
    }
};

QFrame *verticalSeparator(QWidget *parent)
{
    auto *line = new QFrame(parent);
    line->setObjectName(QStringLiteral("toolSeparator"));
    line->setFixedSize(1, 18);
    return line;
}

}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      m_splitter(nullptr),
      m_sidebar(nullptr),
      m_sidebarStack(nullptr),
      m_tree(nullptr),
      m_fsModel(nullptr),
      m_folderLabel(nullptr),
      m_pages(nullptr),
      m_welcomePage(nullptr),
      m_editorPage(nullptr),
      m_recentLayout(nullptr),
      m_tabBar(nullptr),
      m_editorStack(nullptr),
      m_breadcrumb(nullptr),
      m_languagePill(nullptr),
      m_searchBar(nullptr),
      m_explorerButton(nullptr),
      m_themeButton(nullptr),
      m_folderStatus(new QLabel(this)),
      m_positionLabel(new QLabel(this)),
      m_cursorsLabel(new QLabel(this)),
      m_saveStateLabel(new QLabel(this)),
      m_encodingLabel(new QLabel(QStringLiteral("Espaces : 4    UTF-8"), this)),
      m_themeAction(nullptr),
      m_sidebarAction(nullptr),
      m_darkTheme(true)
{
    resize(1280, 800);
    setMinimumSize(800, 520);

    QSettings settings(settingsPath(), QSettings::IniFormat);
    m_recentFiles = settings.value(QStringLiteral("recentFiles")).toStringList();
    const bool dark = settings.value(QStringLiteral("darkTheme"), true).toBool();

    auto *central = new QWidget(this);
    central->setObjectName(QStringLiteral("centralSurface"));
    auto *rootLayout = new QHBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);
    rootLayout->addWidget(buildActivityBar());

    m_splitter = new QSplitter(Qt::Horizontal, central);
    m_splitter->setHandleWidth(1);
    m_splitter->setChildrenCollapsible(false);
    m_splitter->addWidget(buildSidebar());

    m_pages = new QStackedWidget(m_splitter);
    m_welcomePage = buildWelcomePage();
    m_editorPage = buildEditorPage();
    m_pages->addWidget(m_welcomePage);
    m_pages->addWidget(m_editorPage);
    m_splitter->addWidget(m_pages);
    m_splitter->setStretchFactor(1, 1);
    m_splitter->setSizes({250, 1030});
    rootLayout->addWidget(m_splitter, 1);
    setCentralWidget(central);

    createMenus();

    statusBar()->setSizeGripEnabled(false);
    statusBar()->addWidget(m_folderStatus);
    statusBar()->addWidget(m_positionLabel);
    statusBar()->addWidget(m_cursorsLabel);
    statusBar()->addPermanentWidget(m_saveStateLabel);
    statusBar()->addPermanentWidget(m_encodingLabel);

    setTheme(dark);
    showCurrentEditor();
}

QToolButton *MainWindow::iconButton(IconKind kind, const QString &tip, const QString &objectName, QWidget *parent)
{
    auto *button = new QToolButton(parent);
    button->setObjectName(objectName);
    button->setToolTip(tip);
    button->setCursor(Qt::PointingHandCursor);
    button->setAutoRaise(true);
    m_iconButtons.append({button, kind});
    return button;
}

QWidget *MainWindow::buildActivityBar()
{
    auto *bar = new QWidget(this);
    bar->setObjectName(QStringLiteral("activityBar"));
    bar->setAttribute(Qt::WA_StyledBackground, true);
    bar->setFixedWidth(50);
    auto *layout = new QVBoxLayout(bar);
    layout->setContentsMargins(0, 10, 0, 10);
    layout->setSpacing(4);

    auto *brand = new QLabel(QStringLiteral("UIT"), bar);
    brand->setObjectName(QStringLiteral("activityBrand"));
    brand->setAlignment(Qt::AlignCenter);
    layout->addWidget(brand);
    layout->addSpacing(8);

    m_explorerButton = iconButton(IconKind::Files, QStringLiteral("Explorateur (%1)")
                                      .arg(nativeKeys(QKeySequence(Qt::CTRL | Qt::Key_B))),
                                  QStringLiteral("activityButton"), bar);
    m_explorerButton->setCheckable(true);
    m_explorerButton->setChecked(true);
    connect(m_explorerButton, &QToolButton::toggled, this, &MainWindow::setSidebarVisible);

    QToolButton *searchButton = iconButton(IconKind::Search, QStringLiteral("Rechercher (%1)")
                                               .arg(nativeKeys(QKeySequence::Find)),
                                           QStringLiteral("activityButton"), bar);
    connect(searchButton, &QToolButton::clicked, this, [this]() { showSearchBar(false); });

    QToolButton *replaceButton = iconButton(IconKind::Replace, QStringLiteral("Remplacer (%1)")
                                                .arg(nativeKeys(replaceShortcut())),
                                            QStringLiteral("activityButton"), bar);
    connect(replaceButton, &QToolButton::clicked, this, [this]() { showSearchBar(true); });

    for (QToolButton *button : {m_explorerButton, searchButton, replaceButton}) {
        button->setFixedSize(50, 46);
        button->setIconSize(QSize(24, 24));
        layout->addWidget(button);
    }
    layout->addStretch();

    m_themeButton = new QToolButton(bar);
    m_themeButton->setObjectName(QStringLiteral("activityButton"));
    m_themeButton->setCursor(Qt::PointingHandCursor);
    m_themeButton->setFixedSize(50, 46);
    m_themeButton->setIconSize(QSize(22, 22));
    connect(m_themeButton, &QToolButton::clicked, this, [this]() { setTheme(!m_darkTheme); });
    layout->addWidget(m_themeButton);
    return bar;
}

QWidget *MainWindow::buildSidebar()
{
    m_sidebar = new QWidget(this);
    m_sidebar->setObjectName(QStringLiteral("sidebar"));
    m_sidebar->setAttribute(Qt::WA_StyledBackground, true);
    m_sidebar->setMinimumWidth(190);
    auto *layout = new QVBoxLayout(m_sidebar);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    auto *header = new QWidget(m_sidebar);
    header->setFixedHeight(40);
    auto *headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(16, 0, 8, 0);
    headerLayout->setSpacing(2);
    auto *title = new QLabel(QStringLiteral("EXPLORATEUR"), header);
    title->setObjectName(QStringLiteral("sidebarTitle"));
    headerLayout->addWidget(title);
    headerLayout->addStretch();

    QToolButton *newButton = iconButton(IconKind::NewFile, QStringLiteral("Nouveau fichier"),
                                        QStringLiteral("sidebarIconButton"), header);
    QToolButton *folderButton = iconButton(IconKind::OpenFolder, QStringLiteral("Ouvrir un dossier"),
                                           QStringLiteral("sidebarIconButton"), header);
    for (QToolButton *button : {newButton, folderButton}) {
        button->setFixedSize(26, 26);
        button->setIconSize(QSize(16, 16));
        headerLayout->addWidget(button);
    }
    connect(newButton, &QToolButton::clicked, this, [this]() { newFile(); });
    connect(folderButton, &QToolButton::clicked, this, &MainWindow::openFolder);
    layout->addWidget(header);

    m_sidebarStack = new QStackedWidget(m_sidebar);

    auto *empty = new QWidget(m_sidebarStack);
    auto *emptyLayout = new QVBoxLayout(empty);
    emptyLayout->setContentsMargins(16, 8, 16, 16);
    emptyLayout->setSpacing(12);
    auto *hint = new QLabel(QStringLiteral("Aucun dossier ouvert.\nOuvrez un dossier pour parcourir ses fichiers."), empty);
    hint->setObjectName(QStringLiteral("sidebarHint"));
    hint->setWordWrap(true);
    auto *openFolderButton = new QPushButton(QStringLiteral("Ouvrir un dossier"), empty);
    openFolderButton->setObjectName(QStringLiteral("primaryButton"));
    openFolderButton->setCursor(Qt::PointingHandCursor);
    connect(openFolderButton, &QPushButton::clicked, this, &MainWindow::openFolder);
    emptyLayout->addWidget(hint);
    emptyLayout->addWidget(openFolderButton);
    emptyLayout->addStretch();
    m_sidebarStack->addWidget(empty);

    auto *treePage = new QWidget(m_sidebarStack);
    auto *treeLayout = new QVBoxLayout(treePage);
    treeLayout->setContentsMargins(0, 0, 0, 0);
    treeLayout->setSpacing(4);
    m_folderLabel = new QLabel(treePage);
    m_folderLabel->setObjectName(QStringLiteral("folderLabel"));
    m_folderLabel->setContentsMargins(16, 0, 12, 2);
    treeLayout->addWidget(m_folderLabel);

    m_fsModel = new QFileSystemModel(this);
    m_fsModel->setIconProvider(new ExplorerIconProvider);
    m_fsModel->setFilter(QDir::AllDirs | QDir::Files | QDir::NoDotAndDotDot);
    m_fsModel->setReadOnly(true);

    m_tree = new QTreeView(treePage);
    m_tree->setModel(m_fsModel);
    m_tree->setHeaderHidden(true);
    for (int column = 1; column < m_fsModel->columnCount(); ++column)
        m_tree->hideColumn(column);
    m_tree->setIndentation(14);
    m_tree->setAnimated(true);
    m_tree->setIconSize(QSize(16, 16));
    m_tree->setUniformRowHeights(true);
    m_tree->setFrameShape(QFrame::NoFrame);
    m_tree->setEditTriggers(QAbstractItemView::NoEditTriggers);
    connect(m_tree, &QTreeView::activated, this, [this](const QModelIndex &index) {
        if (!m_fsModel->isDir(index))
            openPath(m_fsModel->filePath(index));
    });
    treeLayout->addWidget(m_tree, 1);
    m_sidebarStack->addWidget(treePage);

    layout->addWidget(m_sidebarStack, 1);
    return m_sidebar;
}

QWidget *MainWindow::buildWelcomePage()
{
    auto *page = new QWidget(this);
    page->setObjectName(QStringLiteral("welcomePage"));
    page->setAttribute(Qt::WA_StyledBackground, true);
    auto *outer = new QVBoxLayout(page);
    outer->setContentsMargins(40, 40, 40, 40);
    outer->addStretch(2);

    auto *column = new QWidget(page);
    column->setMaximumWidth(820);
    auto *layout = new QVBoxLayout(column);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(6);

    auto *titleRow = new QHBoxLayout;
    titleRow->setSpacing(0);
    auto *title = new QLabel(QStringLiteral("UIT"), column);
    title->setObjectName(QStringLiteral("welcomeTitle"));
    auto *accent = new QLabel(QStringLiteral("-Pad"), column);
    accent->setObjectName(QStringLiteral("welcomeAccent"));
    titleRow->addWidget(title);
    titleRow->addWidget(accent);
    titleRow->addStretch();
    layout->addLayout(titleRow);

    auto *subtitle = new QLabel(QStringLiteral("Éditeur de code C++ léger : coloration syntaxique, recherche et remplacement, sélection multiple, thèmes clair et sombre."), column);
    subtitle->setObjectName(QStringLiteral("welcomeSubtitle"));
    subtitle->setWordWrap(true);
    layout->addWidget(subtitle);
    layout->addSpacing(26);

    auto makeCard = [column](const QString &titleText, QVBoxLayout *&body) {
        auto *card = new QFrame(column);
        card->setObjectName(QStringLiteral("card"));
        auto *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(18, 16, 18, 16);
        cardLayout->setSpacing(6);
        auto *cardTitle = new QLabel(titleText, card);
        cardTitle->setObjectName(QStringLiteral("cardTitle"));
        cardLayout->addWidget(cardTitle);
        cardLayout->addSpacing(4);
        body = cardLayout;
        return card;
    };

    auto *cards = new QHBoxLayout;
    cards->setSpacing(16);

    QVBoxLayout *startBody = nullptr;
    QFrame *startCard = makeCard(QStringLiteral("Démarrer"), startBody);
    struct StartAction { IconKind icon; QString text; std::function<void()> run; };
    const QList<StartAction> actions = {
        {IconKind::NewFile, QStringLiteral("Nouveau fichier"), [this]() { newFile(); }},
        {IconKind::OpenFile, QStringLiteral("Ouvrir un fichier…"), [this]() { openFile(); }},
        {IconKind::OpenFolder, QStringLiteral("Ouvrir un dossier…"), [this]() { openFolder(); }},
    };
    for (const StartAction &action : actions) {
        auto *button = new QPushButton(action.text, startCard);
        button->setObjectName(QStringLiteral("welcomeAction"));
        button->setCursor(Qt::PointingHandCursor);
        button->setIconSize(QSize(18, 18));
        m_iconButtons.append({button, action.icon});
        connect(button, &QPushButton::clicked, this, action.run);
        startBody->addWidget(button);
    }
    startBody->addStretch();
    cards->addWidget(startCard, 1);

    QVBoxLayout *recentBody = nullptr;
    QFrame *recentCard = makeCard(QStringLiteral("Récents"), recentBody);
    m_recentLayout = new QVBoxLayout;
    m_recentLayout->setSpacing(2);
    recentBody->addLayout(m_recentLayout);
    recentBody->addStretch();
    cards->addWidget(recentCard, 1);
    layout->addLayout(cards);
    layout->addSpacing(16);

    QVBoxLayout *keysBody = nullptr;
    QFrame *keysCard = makeCard(QStringLiteral("Raccourcis clavier"), keysBody);
    auto *grid = new QGridLayout;
    grid->setHorizontalSpacing(16);
    grid->setVerticalSpacing(10);
    const QList<QPair<QString, QKeySequence>> shortcuts = {
        {QStringLiteral("Rechercher"), QKeySequence(QKeySequence::Find)},
        {QStringLiteral("Remplacer"), replaceShortcut()},
        {QStringLiteral("Sélection multiple"), QKeySequence(Qt::CTRL | Qt::Key_D)},
        {QStringLiteral("Nouvel onglet"), QKeySequence(QKeySequence::New)},
        {QStringLiteral("Enregistrer"), QKeySequence(QKeySequence::Save)},
        {QStringLiteral("Changer de thème"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_L)},
    };
    for (int i = 0; i < shortcuts.size(); ++i) {
        auto *name = new QLabel(shortcuts.at(i).first, keysCard);
        name->setObjectName(QStringLiteral("shortcutName"));
        auto *keys = new QLabel(nativeKeys(shortcuts.at(i).second), keysCard);
        keys->setObjectName(QStringLiteral("kbd"));
        const int row = i % 3;
        const int col = (i / 3) * 3;
        grid->addWidget(name, row, col);
        grid->addWidget(keys, row, col + 1, Qt::AlignLeft);
    }
    grid->setColumnStretch(2, 1);
    grid->setColumnMinimumWidth(2, 24);
    grid->setColumnStretch(5, 1);
    keysBody->addLayout(grid);
    layout->addWidget(keysCard);

    auto *center = new QHBoxLayout;
    center->addStretch();
    center->addWidget(column, 10);
    center->addStretch();
    outer->addLayout(center);
    outer->addStretch(3);

    rebuildRecentList();
    return page;
}

void MainWindow::rebuildRecentList()
{
    if (!m_recentLayout)
        return;
    while (QLayoutItem *item = m_recentLayout->takeAt(0)) {
        delete item->widget();
        delete item;
    }

    QStringList existing;
    for (const QString &path : std::as_const(m_recentFiles)) {
        if (QFileInfo::exists(path))
            existing.append(path);
    }

    if (existing.isEmpty()) {
        auto *empty = new QLabel(QStringLiteral("Aucun fichier récent pour le moment."));
        empty->setObjectName(QStringLiteral("emptyHint"));
        m_recentLayout->addWidget(empty);
        return;
    }

    for (const QString &path : existing.mid(0, 5)) {
        const QFileInfo info(path);
        auto *row = new QWidget;
        auto *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        rowLayout->setSpacing(6);
        auto *button = new QPushButton(fileTypeIcon(info.fileName()), info.fileName(), row);
        button->setObjectName(QStringLiteral("welcomeAction"));
        button->setCursor(Qt::PointingHandCursor);
        button->setToolTip(QDir::toNativeSeparators(path));
        connect(button, &QPushButton::clicked, this, [this, path]() { openPath(path); });
        auto *folder = new QLabel(info.dir().dirName(), row);
        folder->setObjectName(QStringLiteral("recentPath"));
        rowLayout->addWidget(button);
        rowLayout->addWidget(folder);
        rowLayout->addStretch();
        m_recentLayout->addWidget(row);
    }
}

void MainWindow::addRecentFile(const QString &path)
{
    const QString absolute = QFileInfo(path).absoluteFilePath();
    m_recentFiles.removeAll(absolute);
    m_recentFiles.prepend(absolute);
    m_recentFiles = m_recentFiles.mid(0, 10);
    QSettings settings(settingsPath(), QSettings::IniFormat);
    settings.setValue(QStringLiteral("recentFiles"), m_recentFiles);
    rebuildRecentList();
}

QWidget *MainWindow::buildEditorPage()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    auto *strip = new QWidget(page);
    strip->setObjectName(QStringLiteral("tabStrip"));
    strip->setAttribute(Qt::WA_StyledBackground, true);
    auto *stripLayout = new QHBoxLayout(strip);
    stripLayout->setContentsMargins(0, 0, 8, 0);
    stripLayout->setSpacing(2);

    m_tabBar = new QTabBar(strip);
    m_tabBar->setDocumentMode(true);
    m_tabBar->setExpanding(false);
    m_tabBar->setMovable(true);
    m_tabBar->setDrawBase(false);
    m_tabBar->setUsesScrollButtons(true);
    m_tabBar->setElideMode(Qt::ElideMiddle);
    m_tabBar->setIconSize(QSize(14, 14));
    connect(m_tabBar, &QTabBar::currentChanged, this, [this]() { showCurrentEditor(); });
    stripLayout->addWidget(m_tabBar, 1);

    struct Tool { IconKind icon; QString tip; std::function<void()> run; bool separatorAfter; };
    const QList<Tool> tools = {
        {IconKind::NewFile, QStringLiteral("Nouveau fichier (%1)").arg(nativeKeys(QKeySequence::New)), [this]() { newFile(); }, false},
        {IconKind::OpenFile, QStringLiteral("Ouvrir un fichier (%1)").arg(nativeKeys(QKeySequence::Open)), [this]() { openFile(); }, false},
        {IconKind::Save, QStringLiteral("Enregistrer (%1)").arg(nativeKeys(QKeySequence::Save)), [this]() { saveFile(); }, true},
        {IconKind::Undo, QStringLiteral("Annuler (%1)").arg(nativeKeys(QKeySequence::Undo)), [this]() { if (CodeEditor *e = currentEditor()) e->undo(); }, false},
        {IconKind::Redo, QStringLiteral("Rétablir (%1)").arg(nativeKeys(QKeySequence::Redo)), [this]() { if (CodeEditor *e = currentEditor()) e->redo(); }, true},
        {IconKind::Search, QStringLiteral("Rechercher (%1)").arg(nativeKeys(QKeySequence::Find)), [this]() { showSearchBar(false); }, false},
    };
    for (const Tool &tool : tools) {
        QToolButton *button = iconButton(tool.icon, tool.tip, QStringLiteral("toolButton"), strip);
        button->setFixedSize(30, 30);
        button->setIconSize(QSize(17, 17));
        connect(button, &QToolButton::clicked, this, tool.run);
        stripLayout->addWidget(button);
        if (tool.separatorAfter) {
            stripLayout->addSpacing(4);
            stripLayout->addWidget(verticalSeparator(strip));
            stripLayout->addSpacing(4);
        }
    }
    layout->addWidget(strip);

    auto *crumbBar = new QWidget(page);
    crumbBar->setObjectName(QStringLiteral("breadcrumbBar"));
    crumbBar->setAttribute(Qt::WA_StyledBackground, true);
    crumbBar->setFixedHeight(32);
    auto *crumbLayout = new QHBoxLayout(crumbBar);
    crumbLayout->setContentsMargins(16, 0, 14, 0);
    m_breadcrumb = new QLabel(crumbBar);
    m_breadcrumb->setObjectName(QStringLiteral("breadcrumb"));
    m_breadcrumb->setTextFormat(Qt::RichText);
    m_languagePill = new QLabel(QStringLiteral("C++"), crumbBar);
    m_languagePill->setObjectName(QStringLiteral("languagePill"));
    crumbLayout->addWidget(m_breadcrumb);
    crumbLayout->addStretch();
    crumbLayout->addWidget(m_languagePill);
    layout->addWidget(crumbBar);

    m_editorStack = new QStackedWidget(page);
    m_editorStack->installEventFilter(this);
    layout->addWidget(m_editorStack, 1);

    m_searchBar = new SearchReplaceBar(m_editorStack);
    m_searchBar->hide();
    connect(m_searchBar, &SearchReplaceBar::searchChanged, this, [this]() { updateMatchInfo(); });
    connect(m_searchBar, &SearchReplaceBar::findNextRequested, this,
            [this](const QString &text, bool caseSensitive) {
                CodeEditor *editor = currentEditor();
                if (editor && !text.isEmpty() && !editor->findNext(text, caseSensitive))
                    m_searchBar->setMatchInfo(QStringLiteral("Aucun résultat"), true);
            });
    connect(m_searchBar, &SearchReplaceBar::findPreviousRequested, this,
            [this](const QString &text, bool caseSensitive) {
                CodeEditor *editor = currentEditor();
                if (editor && !text.isEmpty() && !editor->findPrevious(text, caseSensitive))
                    m_searchBar->setMatchInfo(QStringLiteral("Aucun résultat"), true);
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
                    statusBar()->showMessage(count == 0 ? QStringLiteral("Aucun remplacement")
                                                        : QStringLiteral("%1 remplacement(s) effectué(s)").arg(count),
                                             3000);
                }
            });
    connect(m_searchBar, &SearchReplaceBar::closeRequested, this, [this]() {
        m_searchBar->hide();
        if (CodeEditor *editor = currentEditor())
            editor->setFocus();
    });

    return page;
}

void MainWindow::createMenus()
{
    QMenu *fileMenu = menuBar()->addMenu(QStringLiteral("&Fichier"));
    QAction *newAction = fileMenu->addAction(QStringLiteral("Nouveau fichier"));
    newAction->setShortcut(QKeySequence::New);
    connect(newAction, &QAction::triggered, this, [this]() { newFile(); });

    QAction *openAction = fileMenu->addAction(QStringLiteral("Ouvrir un fichier…"));
    openAction->setShortcut(QKeySequence::Open);
    connect(openAction, &QAction::triggered, this, &MainWindow::openFile);

    QAction *openFolderAction = fileMenu->addAction(QStringLiteral("Ouvrir un dossier…"));
    openFolderAction->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_O));
    connect(openFolderAction, &QAction::triggered, this, &MainWindow::openFolder);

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
    connect(closeAction, &QAction::triggered, this, [this]() {
        if (m_tabBar->count() > 0)
            closeTab(m_tabBar->currentIndex());
    });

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
    replaceAction->setShortcut(replaceShortcut());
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
    m_sidebarAction = viewMenu->addAction(QStringLiteral("Explorateur"));
    m_sidebarAction->setCheckable(true);
    m_sidebarAction->setChecked(true);
    m_sidebarAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_B));
    connect(m_sidebarAction, &QAction::toggled, this, &MainWindow::setSidebarVisible);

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
    QAction *welcomeAction = helpMenu->addAction(QStringLiteral("Page d'accueil"));
    connect(welcomeAction, &QAction::triggered, this, [this]() {
        m_searchBar->hide();
        m_pages->setCurrentWidget(m_welcomePage);
    });
    QAction *aboutAction = helpMenu->addAction(QStringLiteral("À propos de UIT-Pad"));
    aboutAction->setMenuRole(QAction::AboutRole);
    connect(aboutAction, &QAction::triggered, this, [this]() {
        QMessageBox::about(this, QStringLiteral("À propos de UIT-Pad"),
                           QStringLiteral("<b>UIT-Pad</b><br>Éditeur de code C++ réalisé avec Qt Widgets."));
    });
}

void MainWindow::setSidebarVisible(bool visible)
{
    m_sidebar->setVisible(visible);
    if (m_explorerButton && m_explorerButton->isChecked() != visible) {
        const QSignalBlocker blocker(m_explorerButton);
        m_explorerButton->setChecked(visible);
    }
    if (m_sidebarAction && m_sidebarAction->isChecked() != visible) {
        const QSignalBlocker blocker(m_sidebarAction);
        m_sidebarAction->setChecked(visible);
    }
}

CodeEditor *MainWindow::editorAt(int index) const
{
    if (index < 0 || index >= m_tabBar->count())
        return nullptr;
    return qobject_cast<CodeEditor *>(m_tabBar->tabData(index).value<QObject *>());
}

int MainWindow::indexOfEditor(CodeEditor *editor) const
{
    for (int i = 0; i < m_tabBar->count(); ++i) {
        if (editorAt(i) == editor)
            return i;
    }
    return -1;
}

CodeEditor *MainWindow::currentEditor() const
{
    return editorAt(m_tabBar->currentIndex());
}

int MainWindow::documentCount() const
{
    return m_tabBar->count();
}

bool MainWindow::isWelcomeVisible() const
{
    return m_pages->currentWidget() == m_welcomePage;
}

CodeEditor *MainWindow::createEditor()
{
    auto *editor = new CodeEditor(m_editorStack);
    editor->setPlaceholderText(QStringLiteral("Commencez à écrire votre code…"));
    editor->setTheme(editorTheme(m_darkTheme));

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
    m_editorStack->addWidget(editor);

    const QSignalBlocker blocker(m_tabBar);
    const int index = m_tabBar->addTab(editor->displayName());
    m_tabBar->setTabData(index, QVariant::fromValue(static_cast<QObject *>(editor)));

    auto *closeButton = new QToolButton(m_tabBar);
    closeButton->setObjectName(QStringLiteral("tabCloseButton"));
    closeButton->setToolTip(QStringLiteral("Fermer (%1)").arg(nativeKeys(QKeySequence::Close)));
    closeButton->setFixedSize(18, 18);
    closeButton->setIconSize(QSize(12, 12));
    closeButton->setCursor(Qt::PointingHandCursor);
    closeButton->setIcon(makeIcon(IconKind::Close, QColor(uiTheme(m_darkTheme).muted), 12));
    m_iconButtons.append({closeButton, IconKind::Close});
    connect(closeButton, &QToolButton::clicked, this, [this, editor]() { closeTab(indexOfEditor(editor)); });
    connect(closeButton, &QObject::destroyed, this, [this, closeButton]() {
        for (int i = 0; i < m_iconButtons.size(); ++i) {
            if (m_iconButtons.at(i).first == closeButton) {
                m_iconButtons.removeAt(i);
                break;
            }
        }
    });
    m_tabBar->setTabButton(index, QTabBar::RightSide, closeButton);
    m_tabBar->setCurrentIndex(index);

    updateTabTitle(editor);
    showCurrentEditor();
    return editor;
}

void MainWindow::openFile()
{
    QString start = m_folderPath;
    CodeEditor *editor = currentEditor();
    if (editor && !editor->filePath().isEmpty())
        start = QFileInfo(editor->filePath()).absolutePath();
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("Ouvrir un fichier"), start,
        QStringLiteral("Fichiers C++ et texte (*.cpp *.cc *.cxx *.h *.hpp *.txt);;Tous les fichiers (*)"));
    if (!path.isEmpty())
        openPath(path);
}

void MainWindow::openFolder()
{
    const QString path = QFileDialog::getExistingDirectory(this, QStringLiteral("Ouvrir un dossier"), m_folderPath);
    if (!path.isEmpty())
        setFolder(path);
}

void MainWindow::setFolder(const QString &path)
{
    m_folderPath = QFileInfo(path).absoluteFilePath();
    const QModelIndex root = m_fsModel->setRootPath(m_folderPath);
    m_tree->setRootIndex(root);
    m_folderLabel->setText(QFileInfo(m_folderPath).fileName().toUpper());
    m_folderLabel->setToolTip(QDir::toNativeSeparators(m_folderPath));
    m_sidebarStack->setCurrentIndex(1);
    setSidebarVisible(true);
    updateBreadcrumb();
    updateStatus();
}

bool MainWindow::openPath(const QString &path)
{
    const QString canonical = QFileInfo(path).canonicalFilePath();
    for (int i = 0; i < m_tabBar->count(); ++i) {
        CodeEditor *editor = editorAt(i);
        if (!editor->filePath().isEmpty() && QFileInfo(editor->filePath()).canonicalFilePath() == canonical) {
            m_tabBar->setCurrentIndex(i);
            showCurrentEditor();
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
    editor->setFilePath(QFileInfo(path).absoluteFilePath());
    updateTabTitle(editor);
    m_tabBar->setCurrentIndex(indexOfEditor(editor));
    addRecentFile(path);
    showCurrentEditor();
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

    editor->setFilePath(QFileInfo(path).absoluteFilePath());
    editor->document()->setModified(false);
    updateTabTitle(editor);
    updateWindowState();
    updateBreadcrumb();
    updateStatus();
    addRecentFile(path);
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
    QString suggested = editor->filePath();
    if (suggested.isEmpty())
        suggested = (m_folderPath.isEmpty() ? QString() : m_folderPath + QLatin1Char('/'))
            + QStringLiteral("sans_titre.cpp");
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

    m_tabBar->setCurrentIndex(indexOfEditor(editor));
    showCurrentEditor();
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

    m_tabBar->removeTab(indexOfEditor(editor));
    m_editorStack->removeWidget(editor);
    editor->deleteLater();
    showCurrentEditor();
    return true;
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    for (int i = 0; i < m_tabBar->count(); ++i) {
        if (!maybeSave(editorAt(i))) {
            event->ignore();
            return;
        }
    }
    event->accept();
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_editorStack && (event->type() == QEvent::Resize || event->type() == QEvent::Show))
        positionSearchBar();
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::showCurrentEditor()
{
    CodeEditor *editor = currentEditor();
    if (!editor) {
        m_searchBar->hide();
        m_pages->setCurrentWidget(m_welcomePage);
        rebuildRecentList();
    } else {
        m_pages->setCurrentWidget(m_editorPage);
        m_editorStack->setCurrentWidget(editor);
        editor->setFocus();
    }
    updateWindowState();
    updateBreadcrumb();
    updateStatus();
    updateMatchInfo();
}

void MainWindow::positionSearchBar()
{
    if (!m_searchBar)
        return;
    m_searchBar->adjustSize();
    const int width = qMin(m_searchBar->width(), m_editorStack->width() - 40);
    m_searchBar->setGeometry(m_editorStack->width() - width - 26, 10, width,
                             m_searchBar->sizeHint().height());
    m_searchBar->raise();
}

void MainWindow::showSearchBar(bool focusReplacement)
{
    CodeEditor *editor = currentEditor();
    if (!editor)
        editor = newFile();
    m_pages->setCurrentWidget(m_editorPage);
    const QString selected = editor->textCursor().selectedText();
    if (!selected.isEmpty() && !selected.contains(QChar::ParagraphSeparator))
        m_searchBar->setSearchText(selected);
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
    const int index = indexOfEditor(editor);
    if (index < 0)
        return;
    const bool modified = editor->document()->isModified();
    const QString typeName = editor->filePath().isEmpty() ? QStringLiteral("x.cpp") : editor->filePath();
    m_tabBar->setTabText(index, editor->displayName() + (modified ? QStringLiteral("  ●") : QString()));
    m_tabBar->setTabIcon(index, fileTypeIcon(typeName));
    m_tabBar->setTabToolTip(index, editor->filePath().isEmpty() ? QStringLiteral("Document non enregistré")
                                                                : QDir::toNativeSeparators(editor->filePath()));
}

void MainWindow::updateWindowState()
{
    CodeEditor *editor = currentEditor();
    if (!editor) {
        setWindowTitle(QStringLiteral("UIT-Pad"));
        setWindowModified(false);
        setWindowFilePath(QString());
        return;
    }
    setWindowTitle(QStringLiteral("%1[*] - UIT-Pad").arg(editor->displayName()));
    setWindowModified(editor->document()->isModified());
    setWindowFilePath(editor->filePath());
}

void MainWindow::updateBreadcrumb()
{
    CodeEditor *editor = currentEditor();
    if (!editor || !m_breadcrumb)
        return;

    const UiTheme theme = uiTheme(m_darkTheme);
    QStringList parts;
    if (!editor->filePath().isEmpty()) {
        const QString dir = QFileInfo(editor->filePath()).absolutePath();
        if (!m_folderPath.isEmpty() && dir.startsWith(m_folderPath)) {
            const QString relative = QDir(QFileInfo(m_folderPath).absolutePath()).relativeFilePath(dir);
            parts = relative.split(QLatin1Char('/'), Qt::SkipEmptyParts);
        } else {
            parts << QFileInfo(dir).fileName();
        }
    } else if (!m_folderPath.isEmpty()) {
        parts << QFileInfo(m_folderPath).fileName();
    }

    const QString typeName = editor->filePath().isEmpty() ? QStringLiteral("x.cpp") : editor->filePath();
    const QString separator = QStringLiteral("<span style='color:%1'>&nbsp;&nbsp;›&nbsp;&nbsp;</span>").arg(theme.faint);
    QString html;
    for (const QString &part : std::as_const(parts))
        html += part.toHtmlEscaped() + separator;
    html += QStringLiteral("<span style='color:%1'>●</span>&nbsp;<span style='color:%2'>%3</span>")
                .arg(fileTypeColor(typeName).name(), theme.text, editor->displayName().toHtmlEscaped());
    m_breadcrumb->setText(html);

    const QString suffix = QFileInfo(editor->filePath()).suffix().toLower();
    if (suffix == QStringLiteral("h") || suffix == QStringLiteral("hpp"))
        m_languagePill->setText(QStringLiteral("En-tête C++"));
    else if (suffix == QStringLiteral("txt") || suffix == QStringLiteral("md"))
        m_languagePill->setText(QStringLiteral("Texte"));
    else
        m_languagePill->setText(QStringLiteral("C++"));
}

void MainWindow::updateStatus()
{
    m_folderStatus->setText(m_folderPath.isEmpty() ? QStringLiteral("UIT-Pad")
                                                   : QFileInfo(m_folderPath).fileName());

    CodeEditor *editor = currentEditor();
    if (!editor) {
        m_positionLabel->setText(QStringLiteral("Accueil"));
        m_cursorsLabel->clear();
        m_saveStateLabel->clear();
        m_encodingLabel->hide();
        return;
    }
    m_encodingLabel->show();

    const QTextCursor cursor = editor->textCursor();
    m_positionLabel->setText(QStringLiteral("Ln %1, Col %2")
                                 .arg(cursor.blockNumber() + 1)
                                 .arg(cursor.positionInBlock() + 1));

    const int cursors = editor->cursorCount();
    const int selected = cursor.selectedText().size();
    if (cursors > 1)
        m_cursorsLabel->setText(QStringLiteral("%1 curseurs").arg(cursors));
    else if (selected > 0)
        m_cursorsLabel->setText(QStringLiteral("%1 sélectionné(s)").arg(selected));
    else
        m_cursorsLabel->clear();

    m_saveStateLabel->setText(editor->document()->isModified() ? QStringLiteral("● Modifié")
                                                               : QStringLiteral("✓ Enregistré"));
}

void MainWindow::refreshIcons()
{
    const UiTheme theme = uiTheme(m_darkTheme);
    const QColor iconColor(theme.muted);
    for (const auto &entry : std::as_const(m_iconButtons)) {
        const int size = entry.first->iconSize().width() > 0 ? entry.first->iconSize().width() : 18;
        entry.first->setIcon(makeIcon(entry.second, iconColor, size));
    }
    m_themeButton->setIcon(makeIcon(m_darkTheme ? IconKind::Sun : IconKind::Moon, iconColor, 22));
    m_themeButton->setToolTip(m_darkTheme ? QStringLiteral("Passer au thème clair")
                                          : QStringLiteral("Passer au thème sombre"));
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

    const UiTheme theme = uiTheme(dark);
    qApp->setPalette(paletteFor(theme));
    setStyleSheet(styleSheetFor(theme));
    refreshIcons();

    for (int i = 0; i < m_tabBar->count(); ++i)
        editorAt(i)->setTheme(editorTheme(dark));
    updateBreadcrumb();
    updateStatus();

    QSettings settings(settingsPath(), QSettings::IniFormat);
    settings.setValue(QStringLiteral("darkTheme"), dark);
}
