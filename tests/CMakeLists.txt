add_executable(test_compatibility
    test_compatibility.cpp
)

target_link_libraries(test_compatibility PRIVATE
    Img2GifCore
    Img2GifEngine
    Img2GifExport
    Img2GifEffects
    Qt6::Core
    Qt6::Gui
)

enable_testing()
add_test(NAME CompatibilityTest COMMAND test_compatibility)
