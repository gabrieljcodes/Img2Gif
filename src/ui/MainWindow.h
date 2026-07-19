#pragma once

#include "core/ProjectModel.h"
#include "export/ExportManager.h"
#include "ImageListPanel.h"
#include "PreviewWidget.h"
#include "SettingsPanel.h"
#include "ExportDialog.h"

#include <QMainWindow>

namespace Img2Gif {

/// Main application window.
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void openFolder();
    void openFiles();
    void closeAll();
    void importConfig();
    void exportConfig();
    void startExport();

protected:
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private:
    void setupMenuBar();
    void setupCentralWidget();
    void setupStatusBar();

    ProjectModel*   m_model;
    ExportManager*  m_exportManager;

    ImageListPanel* m_imageListPanel;
    PreviewWidget*  m_previewWidget;
    SettingsPanel*  m_settingsPanel;
};

} // namespace Img2Gif
