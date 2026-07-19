# ── Vendored / header-only libraries ────────────────────────────────────

# stb (header-only)
add_library(stb INTERFACE)
target_include_directories(stb INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/stb")

# ── Corrosion (Rust-CMake integration) ────────────────────────────────────
include(FetchContent)

FetchContent_Declare(
    Corrosion
    GIT_REPOSITORY https://github.com/corrosion-rs/corrosion.git
    GIT_TAG v0.5.0
)
FetchContent_MakeAvailable(Corrosion)

# ── gifski ────────────────────────────────────────────────────────────────
FetchContent_Declare(
    gifski
    GIT_REPOSITORY https://github.com/ImageOptim/gifski.git
    GIT_TAG 1.34.0
)
FetchContent_MakeAvailable(gifski)

corrosion_import_crate(
    MANIFEST_PATH ${gifski_SOURCE_DIR}/Cargo.toml
)

# Allow linking against the C API header
target_include_directories(gifski INTERFACE "${gifski_SOURCE_DIR}")
