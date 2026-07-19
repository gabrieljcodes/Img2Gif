cmake_minimum_required(VERSION 3.20)
project(Img2Gif VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# ── Qt6 ─────────────────────────────────────────────────────────────────
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets OpenGL OpenGLWidgets)
qt_standard_project_setup()

# ── vcpkg-managed dependencies ──────────────────────────────────────────
find_package(WebP       CONFIG REQUIRED)
find_package(PNG        REQUIRED)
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
