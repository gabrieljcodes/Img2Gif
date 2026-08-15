# ── Vendored / header-only libraries ────────────────────────────────────

# stb (header-only)
add_library(stb INTERFACE)
target_include_directories(stb INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/stb")

# ── Corrosion (Rust-CMake integration) ────────────────────────────────────
include(FetchContent)

# Automatically hint Rust toolchain path if ~/.cargo/bin exists and not in system PATH
if(NOT DEFINED Rust_COMPILER AND EXISTS "$ENV{HOME}/.cargo/bin/rustc")
    set(Rust_COMPILER "$ENV{HOME}/.cargo/bin/rustc" CACHE FILEPATH "Path to rustc")
endif()
if(NOT DEFINED Rust_CARGO AND EXISTS "$ENV{HOME}/.cargo/bin/cargo")
    set(Rust_CARGO "$ENV{HOME}/.cargo/bin/cargo" CACHE FILEPATH "Path to cargo")
endif()

FetchContent_Declare(
    Corrosion
    GIT_REPOSITORY https://github.com/corrosion-rs/corrosion.git
    GIT_TAG v0.6.1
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

