qt_add_executable(Img2Gif
    main.cpp
    ../../resources/resources.qrc
)

if(WIN32)
    target_sources(Img2Gif PRIVATE ../../resources/app_icon.rc)
endif()

target_link_libraries(Img2Gif PRIVATE
    Img2GifUI
)

# On Windows, use WIN32_EXECUTABLE to suppress the console window.
set_target_properties(Img2Gif PROPERTIES
    WIN32_EXECUTABLE TRUE
)

install(TARGETS Img2Gif
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
    BUNDLE DESTINATION .
)

