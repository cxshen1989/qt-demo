cmake_minimum_required(VERSION 3.16)
project(QtDemo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt5 5.12 REQUIRED COMPONENTS Widgets)

add_executable(qtdemo
    main.cpp
    mainwindow.cpp
    mainwindow.h
    clockwidget.cpp
    clockwidget.h
    taskmodel.cpp
    taskmodel.h
)

target_link_libraries(qtdemo PRIVATE Qt5::Widgets)

if (MSVC)
    target_compile_options(qtdemo PRIVATE /utf-8)
endif()
