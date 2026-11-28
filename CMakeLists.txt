cmake_minimum_required(VERSION 3.24)
project(JarvisGold VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT MSVC)
    message(FATAL_ERROR "J.A.R.V.I.S Gold requires the MSVC toolchain (Visual Studio 2022 Build Tools).")
endif()

# Header-only JSON library, pinned to a stable release.
include(FetchContent)
FetchContent_Declare(nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG        v3.11.3
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(nlohmann_json)

set(SOURCES
    src/main.cpp
    src/models/market_data_io.cpp
    src/models/persian_format.cpp
    src/api/gold_bot_api.cpp
    src/app/config.cpp
    src/app/widget_app.cpp
    src/platform/logging.cpp
    src/platform/desktop_zorder.cpp
    src/platform/startup.cpp
    src/platform/tray_icon.cpp
    src/ui/graphics_device.cpp
    src/ui/composition_surface.cpp
    src/ui/dashboard_renderer.cpp
)

add_executable(jarvis_gold WIN32 ${SOURCES} resources/app.rc)

target_include_directories(jarvis_gold PRIVATE src)
target_compile_definitions(jarvis_gold PRIVATE
    UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)

# Sources contain Persian literals; /utf-8 keeps MSVC from misreading them
# as the system codepage.
target_compile_options(jarvis_gold PRIVATE "/utf-8")

# dwrite_3.h declares IDWriteFactory5 used by the graphics device; force-include
# it so no source file needs an extra include line.
target_compile_options(jarvis_gold PRIVATE "/FI dwrite_3.h")

# The manifest is embedded via resources/app.rc; stop the linker from adding
# its own default manifest (would produce a duplicate MANIFEST resource).
target_link_options(jarvis_gold PRIVATE "/MANIFEST:NO")

target_link_libraries(jarvis_gold PRIVATE
    nlohmann_json::nlohmann_json
    d3d11.lib dxgi.lib d2d1.lib dwrite.lib dcomp.lib
    winhttp.lib shell32.lib ole32.lib user32.lib gdi32.lib
)

# Copy the default configuration template next to the build output so a
# first run has a documented file to fall back on.
file(COPY config/widget.ini DESTINATION ${CMAKE_BINARY_DIR}/config)

# Optional lightweight unit tests (JSON model round-trip, Persian formatting).
option(JARVIS_BUILD_TESTS "Build the jarvis_gold_tests console target" ON)
if(JARVIS_BUILD_TESTS)
    enable_testing()
    add_executable(jarvis_gold_tests tests/test_main.cpp
        src/models/market_data_io.cpp src/models/persian_format.cpp)
    target_include_directories(jarvis_gold_tests PRIVATE src)
    target_compile_options(jarvis_gold_tests PRIVATE "/utf-8")
    target_compile_definitions(jarvis_gold_tests PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_link_libraries(jarvis_gold_tests PRIVATE nlohmann_json::nlohmann_json)
    add_test(NAME jarvis_gold_tests COMMAND jarvis_gold_tests)
endif()
