add_library(Img2GifExport STATIC
    Exporter.h
    GifExporter.h
    WebPExporter.h
    ApngExporter.h
    ExportManager.h
    GifExporter.cpp
    WebPExporter.cpp
    ApngExporter.cpp
    ExportManager.cpp
)

target_include_directories(Img2GifExport PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")

target_link_libraries(Img2GifExport
    PUBLIC  Img2GifCore Img2GifEngine Qt6::Core
    PRIVATE cgif
            WebP::webp
            WebP::libwebpmux
            PNG::PNG
            imagequant
)
