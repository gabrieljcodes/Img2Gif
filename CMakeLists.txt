cmake_minimum_required(VERSION 3.20)
project(Img2Gif VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

include(GNUInstallDirs)

# ── Qt6 ─────────────────────────────────────────────────────────────────
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets OpenGL OpenGLWidgets)
qt_standard_project_setup()

# ── Dependencies ────────────────────────────────────────────────────────
find_package(PNG REQUIRED)

find_package(WebP CONFIG QUIET)
if(NOT TARGET WebP::webp OR NOT TARGET WebP::libwebpmux)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(WEBP REQUIRED IMPORTED_TARGET libwebp libwebpmux)
    if(NOT TARGET WebP::webp)
        add_library(WebP::webp ALIAS PkgConfig::WEBP)
    endif()
    if(NOT TARGET WebP::libwebpmux)
        add_library(WebP::libwebpmux ALIAS PkgConfig::WEBP)
    endif()
endif()

# ── Global include root (enables cross-module includes like "core/Image.h") ─
include_directories("${CMAKE_SOURCE_DIR}/src")

# ── Subdirectories (dependency order) ───────────────────────────────────
add_subdirectory(external)
add_subdirectory(src/core)
add_subdirectory(src/effects)
add_subdirectory(src/engine)
add_subdirectory(src/export)
add_subdirectory(src/ui)
add_subdirectory(src/app)

# ── Tests ───────────────────────────────────────────────────────────────
option(BUILD_TESTS "Build test suite" ON)
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()


# ── Linux Desktop & Icon Installation ───────────────────────────────────
if(UNIX AND NOT APPLE)
    install(FILES resources/img2gif.desktop DESTINATION "${CMAKE_INSTALL_DATADIR}/applications")
    install(FILES resources/icon.png DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps" RENAME img2gif.png)
endif()


