add_library(Img2GifEffects STATIC
    Effect.h
    FadeEffect.h
    CrossfadeEffect.h
    ZoomEffect.h
    PanEffect.h
    RotationEffect.h
    OpacityEffect.h
    SlideTransition.h
    ZoomTransition.h
    FadeEffect.cpp
    CrossfadeEffect.cpp
    ZoomEffect.cpp
    PanEffect.cpp
    RotationEffect.cpp
    OpacityEffect.cpp
    SlideTransition.cpp
    ZoomTransition.cpp
)

target_include_directories(Img2GifEffects PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")

target_link_libraries(Img2GifEffects
    PUBLIC Img2GifCore
)
