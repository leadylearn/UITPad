#ifndef ICONS_H
#define ICONS_H

#include <QColor>
#include <QIcon>
#include <QString>

enum class IconKind
{
    Files,
    Search,
    Replace,
    NewFile,
    OpenFile,
    OpenFolder,
    Save,
    Sun,
    Moon,
    Undo,
    Redo,
    Close,
    Plus,
    Keyboard,
    Clock
};

QIcon makeIcon(IconKind kind, const QColor &color, int size = 18);
QIcon fileTypeIcon(const QString &fileName);
QColor fileTypeColor(const QString &fileName);

#endif
