#include "MainWindow.h"

#include <QApplication>
#include <QMenuBar>
#include <QStatusBar>
#include <QHBoxLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QLabel>
#include <QMimeData>
#include <QUrl>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QDir>

namespace Img2Gif {

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , m_model(new ProjectModel(this))
    , m_exportManager(new ExportManager(this))
{
    setWindowTitle("Img2Gif — Animation Creator");
    setMinimumSize(960, 640);
    resize(1200, 720);
    setAcceptDrops(true);

    setupMenuBar();
    setupCentralWidget();
    setupStatusBar();

    // Connect model changes to status bar update
    connect(m_model, &ProjectModel::imagesChanged, this, [this]() {
        int count = m_model->imagePaths().size();
        statusBar()->showMessage(
            count > 0
                ? QString("%1 images loaded").arg(count)
                : "No images loaded — open a folder to begin."
        );
    });
}

// ─────────────────────────────────────────────────────────────────────────────
// Menu Bar
// ─────────────────────────────────────────────────────────────────────────────

void MainWindow::setupMenuBar() {
    auto* fileMenu = menuBar()->addMenu("&File");

    auto* openAction = fileMenu->addAction("&Open Folder...");
    openAction->setShortcut(QKeySequence("Ctrl+O"));
    connect(openAction, &QAction::triggered, this, &MainWindow::openFolder);

    auto* openFilesAction = fileMenu->addAction("Open &File(s)...");
    openFilesAction->setShortcut(QKeySequence("Ctrl+Shift+O"));
    connect(openFilesAction, &QAction::triggered, this, &MainWindow::openFiles);

    auto* closeAllAction = fileMenu->addAction("&Close All");
    connect(closeAllAction, &QAction::triggered, this, &MainWindow::closeAll);

    fileMenu->addSeparator();

    auto* exportAction = fileMenu->addAction("&Export...");
    exportAction->setShortcut(QKeySequence("Ctrl+E"));
    connect(exportAction, &QAction::triggered, this, &MainWindow::startExport);

    fileMenu->addSeparator();

    auto* quitAction = fileMenu->addAction("&Quit");
    quitAction->setShortcut(QKeySequence("Ctrl+Q"));
    connect(quitAction, &QAction::triggered, qApp, &QApplication::quit);

    auto* helpMenu = menuBar()->addMenu("&Help");
    auto* aboutAction = helpMenu->addAction("&About Img2Gif");
    connect(aboutAction, &QAction::triggered, this, [this]() {
        QMessageBox::about(this, "About Img2Gif",
            "<h3>Img2Gif v1.0</h3>"
            "<p>A modern animation creator that converts image sequences "
            "into GIF, Animated WebP, and APNG files.</p>"
            "<p>Built with Qt 6, libimagequant, cgif, and libwebp.</p>"
        );
    });
}

// ─────────────────────────────────────────────────────────────────────────────
// Central Widget
// ─────────────────────────────────────────────────────────────────────────────

void MainWindow::setupCentralWidget() {
    auto* central = new QWidget;
    auto* layout  = new QHBoxLayout(central);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->setSpacing(4);

    // Left: image list
    m_imageListPanel = new ImageListPanel(m_model);
    layout->addWidget(m_imageListPanel);

    // Centre: preview
    m_previewWidget = new PreviewWidget(m_model);
    layout->addWidget(m_previewWidget, 1); // stretches

    // Right: settings
    m_settingsPanel = new SettingsPanel(m_model);
    connect(m_settingsPanel, &SettingsPanel::exportRequested,
            this, &MainWindow::startExport);
    layout->addWidget(m_settingsPanel);

    setCentralWidget(central);
}

// ─────────────────────────────────────────────────────────────────────────────
// Status Bar
// ─────────────────────────────────────────────────────────────────────────────

void MainWindow::setupStatusBar() {
    statusBar()->showMessage("No images loaded — open a folder to begin.");
}

// ─────────────────────────────────────────────────────────────────────────────
// Actions
// ─────────────────────────────────────────────────────────────────────────────

void MainWindow::openFolder() {
    QString dir = QFileDialog::getExistingDirectory(this, "Select Image Folder");
    if (dir.isEmpty()) return;

    m_model->loadFolder(dir);

    // Auto-detect resolution from first image
    if (!m_model->imagePaths().isEmpty()) {
        QImage first(m_model->imagePaths().first());
        if (!first.isNull()) {
            m_model->setOutputWidth(first.width());
            m_model->setOutputHeight(first.height());
        }
    }
}

void MainWindow::startExport() {
    if (m_model->imagePaths().isEmpty()) {
        QMessageBox::warning(this, "No Images",
                             "Please open a folder with images first.");
        return;
    }

    // Determine file extension
    QString filter;
    QString defaultSuffix;
    switch (m_model->outputFormat()) {
    case OutputFormat::GIF:
        filter = "GIF Files (*.gif)";
        defaultSuffix = ".gif";
        break;
    case OutputFormat::WebP:
        filter = "WebP Files (*.webp)";
        defaultSuffix = ".webp";
        break;
    case OutputFormat::APNG:
        filter = "APNG Files (*.png)";
        defaultSuffix = ".png";
        break;
    }

    QString outputPath = QFileDialog::getSaveFileName(
        this, "Export Animation", QString(), filter);
    if (outputPath.isEmpty()) return;

    // Ensure extension
    if (!outputPath.endsWith(defaultSuffix, Qt::CaseInsensitive)) {
        outputPath += defaultSuffix;
    }

    // Show progress dialog
    auto* dialog = new ExportDialog(this);

    connect(m_exportManager, &ExportManager::renderProgress,
            dialog, &ExportDialog::setRenderProgress,
            Qt::QueuedConnection);

    connect(m_exportManager, &ExportManager::encodeProgress,
            dialog, &ExportDialog::setEncodeProgress,
            Qt::QueuedConnection);

    connect(m_exportManager, &ExportManager::exportFinished,
            dialog, &ExportDialog::setFinished,
            Qt::QueuedConnection);

    connect(dialog, &ExportDialog::cancelRequested,
            m_exportManager, &ExportManager::cancel);

    m_exportManager->startExport(m_model, outputPath);
    dialog->exec();
    dialog->deleteLater();
}

void MainWindow::openFiles() {
    QStringList files = QFileDialog::getOpenFileNames(
        this, "Select Images", QString(),
        "Images (*.png *.jpg *.jpeg *.bmp *.tga);;All Files (*.*)"
    );
    if (!files.isEmpty()) {
        int previousCount = m_model->imagePaths().size();
        m_model->addFiles(files);
        
        if (previousCount == 0 && !m_model->imagePaths().isEmpty()) {
            QImage first(m_model->imagePaths().first());
            if (!first.isNull()) {
                m_model->setOutputWidth(first.width());
                m_model->setOutputHeight(first.height());
            }
        }
    }
}

void MainWindow::closeAll() {
    m_model->clearAll();
}

void MainWindow::dragEnterEvent(QDragEnterEvent* event) {
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void MainWindow::dropEvent(QDropEvent* event) {
    const QMimeData* mimeData = event->mimeData();
    if (mimeData->hasUrls()) {
        QList<QUrl> urlList = mimeData->urls();
        QStringList filesToAdd;
        
        for (const QUrl& url : urlList) {
            if (url.isLocalFile()) {
                QString path = url.toLocalFile();
                QFileInfo fi(path);
                if (fi.isDir()) {
                    QDir dir(path);
                    QFileInfoList entries = dir.entryInfoList(QDir::Files | QDir::NoDotAndDotDot, QDir::Name);
                    for (const auto& entry : entries) {
                        filesToAdd.append(entry.absoluteFilePath());
                    }
                } else {
                    filesToAdd.append(path);
                }
            }
        }
        
        if (!filesToAdd.isEmpty()) {
            int previousCount = m_model->imagePaths().size();
            m_model->addFiles(filesToAdd);
            
            if (previousCount == 0 && !m_model->imagePaths().isEmpty()) {
                QImage first(m_model->imagePaths().first());
                if (!first.isNull()) {
                    m_model->setOutputWidth(first.width());
                    m_model->setOutputHeight(first.height());
                }
            }
        }
        event->acceptProposedAction();
    }
}

} // namespace Img2Gif
