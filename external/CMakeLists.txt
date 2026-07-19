# ── Vendored / header-only libraries ────────────────────────────────────

# stb (header-only)
add_library(stb INTERFACE)
target_include_directories(stb INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/stb")

# cgif (compiled as static C library)
add_library(cgif STATIC
    cgif/src/cgif.c
    cgif/src/cgif_raw.c
    cgif/src/cgif_rgb.c
)
target_include_directories(cgif PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/cgif/inc")

# ── libimagequant ──────────────────────────────────────────────────────────
add_library(imagequant STATIC
    libimagequant/blur.c
    libimagequant/kmeans.c
    libimagequant/libimagequant.c
    libimagequant/mediancut.c
    libimagequant/mempool.c
    libimagequant/nearest.c
    libimagequant/pam.c
    libimagequant/remap.c
)
target_include_directories(imagequant PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/libimagequant")
# Enable C99 for libimagequant
set_target_properties(imagequant PROPERTIES C_STANDARD 99)
set_target_properties(cgif PROPERTIES
    C_STANDARD   99
    POSITION_INDEPENDENT_CODE ON
)
