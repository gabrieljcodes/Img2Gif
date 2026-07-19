add_library(Img2GifEngine STATIC
    AnimationRenderer.h
    AnimationRenderer.cpp
)

target_include_directories(Img2GifEngine PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")

target_link_libraries(Img2GifEngine
    PUBLIC Img2GifCore Img2GifEffects Qt6::OpenGL Qt6::OpenGLWidgets
)
