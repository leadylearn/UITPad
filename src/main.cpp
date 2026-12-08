#include "MainWindow.h"

#include <QApplication>
#include <QStringList>

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    QApplication::setApplicationName(QStringLiteral("UIT-Pad"));
    QApplication::setApplicationDisplayName(QStringLiteral("UIT-Pad"));
    QApplication::setStyle(QStringLiteral("Fusion"));

    MainWindow window;
    const QStringList arguments = QApplication::arguments().mid(1);
    for (const QString &path : arguments)
        window.openPath(path);
    window.show();

    return application.exec();
}
