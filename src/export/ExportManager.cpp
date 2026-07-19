#include "ExportManager.h"

#include "GifExporter.h"
#include "WebPExporter.h"
#include "ApngExporter.h"

#include <QFileInfo>

namespace Img2Gif {

ExportManager::ExportManager(QObject* parent)
    : QObject(parent)
{}

ExportManager::~ExportManager() {
    cancel();
}

void ExportManager::startExport(ProjectModel* model, const QString& outputPath) {
    if (m_running) return;

    m_running   = true;
    m_cancelled = false;

    // Run export on a background thread
    m_workerThread = QThread::create([this, model, outputPath]() {
        doExport(model, outputPath);
    });
    m_workerThread->start();
}

void ExportManager::cancel() {
    m_cancelled = true;
    if (m_workerThread) {
        m_workerThread->quit();
        m_workerThread->wait();
        delete m_workerThread;
        m_workerThread = nullptr;
    }
    m_running = false;
}

void ExportManager::doExport(ProjectModel* model, const QString& outputPath) {
    // ── Phase 1: Render all RGBA frames ──────────────────────────────────
    AnimationRenderer renderer(model);
    connect(&renderer, &AnimationRenderer::renderProgress,
            this,      &ExportManager::renderProgress,
            Qt::QueuedConnection);

    renderer.rebuild();
    std::vector<Image> frames = renderer.renderAllFrames();

    if (m_cancelled || frames.empty()) {
        m_running = false;
        emit exportFinished(false, m_cancelled ? "Export cancelled." : "No frames rendered.");
        return;
    }

    // ── Phase 2: Encode ──────────────────────────────────────────────────
    ExportSettings settings;
    settings.fps        = model->fps();
    settings.width      = model->outputWidth();
    settings.height     = model->outputHeight();
    settings.loop       = model->loop();
    settings.gifQuality = model->gifQuality();

    std::unique_ptr<Exporter> exporter;
    switch (model->outputFormat()) {
    case OutputFormat::GIF:
        exporter = std::make_unique<GifExporter>();
        break;
    case OutputFormat::WebP:
        exporter = std::make_unique<WebPExporter>();
        break;
    case OutputFormat::APNG:
        exporter = std::make_unique<ApngExporter>();
        break;
    }

    connect(exporter.get(), &Exporter::progressChanged,
            this,           &ExportManager::encodeProgress,
            Qt::QueuedConnection);

    bool success = exporter->exportAnimation(frames, settings, outputPath);

    m_running = false;
    emit exportFinished(success, success ? QString() : "Export failed.");
}

} // namespace Img2Gif
