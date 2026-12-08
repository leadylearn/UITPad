# UIT-Pad — éditeur de texte C++ en Qt

## But de cette version

UIT-Pad est un éditeur de texte C++ construit avec Qt Widgets. Son interface comprend les commandes de fichiers, une barre de recherche/remplacement, un éditeur avec numéros de ligne, la coloration syntaxique C++, les sélections multiples et un thème clair/sombre.

Raccourcis principaux (sur Mac, `Ctrl` devient `Cmd`) : `Ctrl+N` nouvel onglet, `Ctrl+O` ouvrir, `Ctrl+S` enregistrer, `Ctrl+Maj+S` enregistrer sous, `Ctrl+W` fermer l'onglet, `Ctrl+F` rechercher, `Ctrl+H` remplacer (`Cmd+Option+F` sur Mac), `Ctrl+G` occurrence suivante, `Ctrl+D` ajouter l'occurrence suivante, `Ctrl+Maj+L` changer de thème et `Échap` fermer la recherche ou annuler les curseurs multiples.

## Organisation des fichiers

```text
EditeurCpp/
├── CMakeLists.txt
├── README.md
└── src/
    ├── main.cpp
    ├── MainWindow.h
    ├── MainWindow.cpp
    ├── CodeEditor.h
    ├── CodeEditor.cpp
    ├── CppHighlighter.h
    ├── CppHighlighter.cpp
    ├── SearchReplaceBar.h
    ├── SearchReplaceBar.cpp
    ├── Icons.h
    └── Icons.cpp
```

- `CMakeLists.txt` décrit la construction du programme et indique à CMake d'utiliser Qt 6 Widgets. `CMAKE_AUTOMOC` permet à Qt de traiter les classes qui utilisent `Q_OBJECT`.
- `src/main.cpp` démarre Qt, crée la fenêtre principale, l'affiche et lance la boucle d'événements. La boucle permet à l'application de réagir aux clics et aux frappes clavier.
- `src/MainWindow.h` et `src/MainWindow.cpp` assemblent l'interface UIT-Pad, les menus, les actions de fichiers, les thèmes et la barre d'état.
- `src/CodeEditor.h` et `src/CodeEditor.cpp` définissent l'éditeur de code : numéros de ligne, recherche/remplacement, sélection multiple et édition simultanée.
- `src/CppHighlighter.h` et `src/CppHighlighter.cpp` colorent les mots-clés, types Qt, nombres, chaînes, préprocesseurs et commentaires.
- `src/Icons.h` et `src/Icons.cpp` dessinent les icônes de l'interface avec `QPainter`, sans fichier image.
- `src/SearchReplaceBar.h` et `src/SearchReplaceBar.cpp` fournissent les champs de recherche/remplacement et émettent les signaux utilisés par `MainWindow`.

### Pourquoi un `.h` et un `.cpp` ?

Le fichier `.h` expose le contrat de la classe : son nom, ses méthodes et ses données membres. Le fichier `.cpp` contient les détails de réalisation. Cela évite de mélanger toute l'application dans un seul fichier et permet à deux personnes de travailler sur des composants distincts. Une classe qui utilise le système de signaux/slots de Qt porte `Q_OBJECT`; CMake doit alors activer `CMAKE_AUTOMOC`.

## Prérequis et compilation

Il faut CMake, un compilateur C++17 et Qt 6 avec le module Widgets. Depuis le dossier `EditeurCpp` :

```bash
cmake -S . -B build
cmake --build build
```

Puis lancer l'exécutable :

- Linux/macOS : `./build/EditeurCpp`
- Windows : `build/Debug/EditeurCpp.exe` ou le chemin d'exécutable généré par votre générateur CMake.

Si votre projet scolaire utilise Qt 5, il faudra remplacer `Qt6` par `Qt5` dans `CMakeLists.txt` et adapter la configuration selon votre installation. Cette version est configurée pour Qt 6.

## Présentation au professeur

> « `MainWindow` gère les menus, les fichiers et l'interface. `SearchReplaceBar` émet les demandes de recherche et de remplacement; `CodeEditor` les exécute et gère aussi les curseurs multiples. `CppHighlighter` applique la coloration syntaxique au document de l'éditeur. »

Démonstration : ouvrir ou créer un fichier, rechercher/remplacer du texte, essayer `Ctrl+D` puis saisir du texte, annuler avec `Ctrl+Z`, et changer de thème depuis **Affichage**.

## Travail à deux avec GitHub

Convenez d'abord de la branche principale (`main`) et vérifiez que les deux machines peuvent compiler le projet. Une répartition possible après cette première base :

- Personne A : `MainWindow` et les actions de fenêtre.
- Personne B : `SearchReplaceBar`, dans ses propres fichiers `.h` et `.cpp`.
- Plus tard : intégrer `CppHighlighter` et le fichier original de déclarations en déplaçant progressivement les interfaces dans des en-têtes dédiés.

Ne modifiez pas en même temps le même fichier sans coordination. Pour la prochaine tâche, chacun peut créer une branche séparée :

```bash
git switch main
git pull
git switch -c feature/nom-de-la-tache
# modifier le code, puis compiler et tester
git add CMakeLists.txt README.md src/
git commit -m "Ajoute le prototype de la fenêtre principale"
git push -u origin feature/nom-de-la-tache
```

Remplacez le chemin de `git add` par les fichiers réellement modifiés. Ensuite, ouvrez une pull request GitHub, décrivez le changement et dites comment le tester. Le camarade relit la pull request avant fusion dans `main`.

> Note : si le dépôt existe déjà et contient des fichiers, copiez uniquement les fichiers du projet qui ne sont pas présents; ne remplacez pas les fichiers de votre camarade sans comparaison préalable.

## Vérifications conseillées

Tester les commandes Nouveau/Ouvrir/Enregistrer, la confirmation en cas de modifications non enregistrées, la recherche avec et sans respect de la casse, les remplacements, les sélections multiples et les deux thèmes.
