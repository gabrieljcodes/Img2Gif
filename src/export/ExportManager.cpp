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

    // ── Phase 1: Render all RGBA frames on the MAIN thread (GPU accelerated) ─
    AnimationRenderer renderer(model);
    connect(&renderer, &AnimationRenderer::renderProgress,
            this,      &ExportManager::renderProgress,
            Qt::DirectConnection);

    renderer.rebuild();
    std::vector<Image> frames = renderer.renderAllFrames();

    if (m_cancelled || frames.empty()) {
        m_running = false;
        emit exportFinished(false, m_cancelled ? "Export cancelled." : "No frames rendered.");
        return;
    }

    // ── Capture settings before going to background thread ───────────────
    ExportSettings settings;
    settings.fps        = model->fps();
    settings.width      = model->outputWidth();
    settings.height     = model->outputHeight();
    settings.loop       = model->loop();
    settings.gifQuality = model->gifQuality();
    settings.webpQuality = model->webpQuality();

    OutputFormat format = model->outputFormat();

    // ── Phase 2: Encode on a background thread (CPU-bound, no GPU needed) ─
    m_workerThread = QThread::create([this, frames = std::move(frames), settings, format, outputPath]() mutable {
        doEncode(std::move(frames), settings, format, outputPath);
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

void ExportManager::doEncode(std::vector<Image> frames, ExportSettings settings,
                             OutputFormat format, const QString& outputPath) {
    std::unique_ptr<Exporter> exporter;
    switch (format) {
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
