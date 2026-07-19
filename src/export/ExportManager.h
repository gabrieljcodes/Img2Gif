#pragma once

#include "Exporter.h"
#include "core/ProjectModel.h"
#include "engine/AnimationRenderer.h"

#include <QObject>
#include <QThread>
#include <QString>

#include <memory>

namespace Img2Gif {

/// Orchestrates the export workflow: renders all frames on a background thread,
/// then encodes them using the appropriate format exporter.
class ExportManager : public QObject {
    Q_OBJECT

public:
    explicit ExportManager(QObject* parent = nullptr);
    ~ExportManager() override;

    /// Start an asynchronous export.
    void startExport(ProjectModel* model, const QString& outputPath);

    /// Cancel a running export.
    void cancel();

    bool isRunning() const { return m_running; }

signals:
    void renderProgress(int current, int total);
    void encodeProgress(int current, int total);
    void exportFinished(bool success, const QString& errorMessage);

private:
    void doEncode(std::vector<Image> frames, ExportSettings settings,
                  OutputFormat format, const QString& outputPath);

    QThread* m_workerThread = nullptr;
    bool     m_running      = false;
    bool     m_cancelled    = false;
};

} // namespace Img2Gif
