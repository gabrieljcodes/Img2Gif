#include "ui/MainWindow.h"
#include "ui/DarkTheme.h"

#include <QApplication>
#include <QIcon>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    // Application metadata
    QApplication::setApplicationName("Img2Gif");
    QApplication::setApplicationVersion("1.0.0");
    QApplication::setOrganizationName("Img2Gif");
    QApplication::setWindowIcon(QIcon(":/icon.png"));

    // Apply dark theme
    Img2Gif::applyDarkTheme(app);

    // Create and show main window
    Img2Gif::MainWindow window;
    window.show();

    return app.exec();
}
