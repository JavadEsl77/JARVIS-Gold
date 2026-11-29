cmake_minimum_required(VERSION 3.21)
project(JarvisGoldQtPrototype VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS Quick QuickControls2)
qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(JarvisGoldQtPrototype WIN32 main.cpp)

qt_add_qml_module(JarvisGoldQtPrototype
    URI JarvisGold
    VERSION 1.0
    QML_FILES Main.qml
)

set_source_files_properties(
    "${CMAKE_CURRENT_SOURCE_DIR}/../../resources/vazirmatn-ui-regular.ttf"
    PROPERTIES QT_RESOURCE_ALIAS "vazirmatn-ui-regular.ttf"
)

qt_add_resources(JarvisGoldQtPrototype "jarvis_fonts"
    PREFIX "/fonts"
    FILES "${CMAKE_CURRENT_SOURCE_DIR}/../../resources/vazirmatn-ui-regular.ttf"
)

qt_add_resources(JarvisGoldQtPrototype "jarvis_assets"
    PREFIX "/assets"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/assets"
    FILES "${CMAKE_CURRENT_SOURCE_DIR}/assets/jarvis-logo-transparent.png"
)

target_link_libraries(JarvisGoldQtPrototype PRIVATE Qt6::Quick Qt6::QuickControls2)

set_target_properties(JarvisGoldQtPrototype PROPERTIES
    WIN32_EXECUTABLE TRUE
    OUTPUT_NAME "JARVIS-Gold-Qt-Prototype"
)
