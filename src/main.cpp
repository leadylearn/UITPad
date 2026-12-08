#include "MainWindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    // Initialise Qt et transmet a l'application les arguments de lancement.
    QApplication application(argc, argv);

    // Cree puis affiche la fenetre principale de l'editeur.
    MainWindow window;
    window.show();

    // Traite les evenements Qt jusqu'a la fermeture de la fenetre.
    return application.exec();
}
