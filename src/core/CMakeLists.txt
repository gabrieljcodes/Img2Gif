add_library(Img2GifCore STATIC
    Easing.h
    Image.h
    ProjectModel.h
    Timeline.h
    Image.cpp
    ProjectModel.cpp
    Timeline.cpp
    MediaExtractor.cpp
)

target_include_directories(Img2GifCore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")

target_link_libraries(Img2GifCore
    PUBLIC  Qt6::Core Qt6::Gui
    PRIVATE stb
)
