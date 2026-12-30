cmake_minimum_required(VERSION 3.21)
project(CADSketcher LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_library(sketcher STATIC
    CAD-Sketcher/CADSketcher.cpp
    CAD-Sketcher/CADSketcher.h
    CAD-Sketcher/Shape.cpp
    CAD-Sketcher/Shape.h
    CAD-Sketcher/SketchCanvas.cpp
    CAD-Sketcher/SketchCanvas.h
    CAD-Sketcher/SketchDocument.cpp
    CAD-Sketcher/SketchDocument.h
)
target_include_directories(sketcher PUBLIC CAD-Sketcher)
target_link_libraries(sketcher PUBLIC Qt6::Widgets)
target_precompile_headers(sketcher PRIVATE CAD-Sketcher/stdafx.h)
if(MSVC)
    target_compile_options(sketcher PUBLIC /W4)
endif()

add_executable(CAD-Sketcher WIN32 CAD-Sketcher/main.cpp)
target_link_libraries(CAD-Sketcher PRIVATE sketcher)

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_executable(SketchTests tests/SketchTests.cpp)
    target_link_libraries(SketchTests PRIVATE sketcher Qt6::Test)
    add_test(NAME SketchTests COMMAND SketchTests)
endif()
