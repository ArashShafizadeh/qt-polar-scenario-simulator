cmake_minimum_required(VERSION 3.21)
project(qt-polar-scenario-simulator VERSION 1.0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(QPSS_BUILD_GUI "Build the Qt desktop application" ON)
option(QPSS_BUILD_TESTS "Build the dependency-free core tests" ON)

add_library(qpss_core STATIC
    src/core/scenario.cpp
    src/core/demo_scenario.cpp
)
target_include_directories(qpss_core PUBLIC src)

if(QPSS_BUILD_GUI)
    find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

    if(QT_VERSION_MAJOR EQUAL 6)
        find_package(Qt6 REQUIRED COMPONENTS OpenGLWidgets)
    endif()

    set(CMAKE_AUTOMOC ON)
    set(CMAKE_AUTOUIC ON)
    set(CMAKE_AUTORCC ON)

    add_executable(qt-polar-scenario-simulator
        src/app/main.cpp
        src/app/mainwindow.cpp
        src/app/mainwindow.h
        src/widgets/polar_view.cpp
        src/widgets/polar_view.h
        src/qt/scenario_json.cpp
        src/qt/scenario_json.h
    )
    target_include_directories(qt-polar-scenario-simulator PRIVATE src)
    target_link_libraries(qt-polar-scenario-simulator PRIVATE
        qpss_core
        Qt${QT_VERSION_MAJOR}::Widgets
    )
    if(QT_VERSION_MAJOR EQUAL 6)
        target_link_libraries(qt-polar-scenario-simulator PRIVATE Qt6::OpenGLWidgets)
    endif()

    if(WIN32)
        set_target_properties(qt-polar-scenario-simulator PROPERTIES WIN32_EXECUTABLE TRUE)
    endif()
endif()

if(QPSS_BUILD_TESTS)
    enable_testing()
    add_executable(qpss_core_tests tests/test_scenario.cpp)
    target_link_libraries(qpss_core_tests PRIVATE qpss_core)
    add_test(NAME qpss_core_tests COMMAND qpss_core_tests)
endif()
