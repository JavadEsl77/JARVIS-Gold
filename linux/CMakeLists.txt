cmake_minimum_required(VERSION 3.21)
project(JarvisGoldLinux VERSION 1.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Quick QuickControls2 Network)
qt_standard_project_setup(REQUIRES 6.5)
qt_policy(SET QTP0004 NEW)

qt_add_executable(jarvis-gold-linux WIN32
    src/main.cpp
    src/market_controller.cpp
    src/market_controller.hpp
    src/linux_window_integration.cpp
    src/linux_window_integration.hpp
)

qt_add_qml_module(jarvis-gold-linux
    URI JarvisGold.Linux
    VERSION 1.0
    QML_FILES qml/Main.qml
)

set_source_files_properties(
    "${CMAKE_CURRENT_SOURCE_DIR}/../resources/vazirmatn-ui-regular.ttf"
    PROPERTIES QT_RESOURCE_ALIAS "vazirmatn-ui-regular.ttf"
)
qt_add_resources(jarvis-gold-linux "jarvis_fonts"
    PREFIX "/fonts"
    FILES "${CMAKE_CURRENT_SOURCE_DIR}/../resources/vazirmatn-ui-regular.ttf"
)

set_source_files_properties(
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/jarvis-logo-transparent.png"
    PROPERTIES QT_RESOURCE_ALIAS "jarvis-logo-transparent.png"
)
qt_add_resources(jarvis-gold-linux "jarvis_assets"
    PREFIX "/assets"
    FILES "${CMAKE_CURRENT_SOURCE_DIR}/assets/jarvis-logo-transparent.png"
)

qt_add_resources(jarvis-gold-linux "jarvis_ui_assets"
    PREFIX "/assets"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/assets"
    FILES "${CMAKE_CURRENT_SOURCE_DIR}/assets/settings.svg"
)

target_link_libraries(jarvis-gold-linux PRIVATE
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Network
)

if(UNIX AND NOT APPLE)
    find_package(X11 QUIET)
    if(X11_FOUND)
        target_compile_definitions(jarvis-gold-linux PRIVATE JARVIS_HAVE_X11=1)
        target_link_libraries(jarvis-gold-linux PRIVATE X11::X11)
    endif()
endif()

set_target_properties(jarvis-gold-linux PROPERTIES
    OUTPUT_NAME "jarvis-gold"
)

include(GNUInstallDirs)
install(TARGETS jarvis-gold-linux RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES packaging/io.github.JavadEsl77.JARVISGold.desktop
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES assets/jarvis-logo-transparent.png
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/512x512/apps
        RENAME io.github.JavadEsl77.JARVISGold.png)

