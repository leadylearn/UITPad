cmake_minimum_required(VERSION 3.16)
project(EditeurCpp VERSION 0.1 LANGUAGES CXX)

# Utilise C++17 et active les outils Qt qui traitent les macros et les ressources.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON) # Permet d'integrer les ressources Qt (images, icones, etc.).

# L'application utilise les composants graphiques Qt Widgets.
find_package(Qt6 REQUIRED COMPONENTS Widgets)

# Liste les fichiers sources et en-tetes qui composent l'editeur.
add_executable(EditeurCpp
    src/main.cpp
    src/MainWindow.h
    src/MainWindow.cpp
    src/CodeEditor.h
    src/CodeEditor.cpp
    src/CppHighlighter.h
    src/CppHighlighter.cpp
    src/SearchReplaceBar.cpp
    src/SearchReplaceBar.h
)

target_link_libraries(EditeurCpp PRIVATE Qt6::Widgets)
