cmake_minimum_required(VERSION 3.5)

project(FotonQtProject VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt5 REQUIRED COMPONENTS Widgets Charts)

add_executable(FotonQtProject
    ${PROJECT_SOURCES}
    imageviewer.h
    imageviewer.cpp


    bmpreader.h
    bmpreader.cpp
    imageanalyzer.h
    imageanalyzer.cpp
    imagestatisticsdialog.h
    imagestatisticsdialog.cpp
    imagestatisticchartdialog.h
    imagestatisticchartdialog.cpp
    imagepixmapitem.h imagepixmapitem.cpp
    imagegraphicsscene.h imagegraphicsscene.cpp
    imagegraphicsview.h imagegraphicsview.cpp
    main.cpp
    bmptilereader.h bmptilereader.cpp
    tileinfo.h tileinfo.cpp


)

target_link_libraries(${PROJECT_NAME} PRIVATE Qt5::Widgets Qt5::Charts)
