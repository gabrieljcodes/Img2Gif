add_library(Img2GifUI STATIC
    DarkTheme.h
    ImageListPanel.h
    PreviewWidget.h
    SettingsPanel.h
    ExportDialog.h
    MainWindow.h
    DarkTheme.cpp
    ImageListPanel.cpp
    PreviewWidget.cpp
    SettingsPanel.cpp
    ExportDialog.cpp
    MainWindow.cpp
)

target_include_directories(Img2GifUI PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")

target_link_libraries(Img2GifUI
    PUBLIC  Qt6::Core Qt6::Gui Qt6::Widgets
            Img2GifCore Img2GifEngine Img2GifExport
)
