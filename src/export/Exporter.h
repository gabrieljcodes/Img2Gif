#pragma once

#include "core/Image.h"

#include <QObject>
#include <QString>

#include <vector>

namespace Img2Gif {

/// Settings passed to all exporters.
struct ExportSettings {
    int   fps          = 15;
    int   width        = 640;
    int   height       = 480;
    bool  loop         = true; // If true, animation loops infinitely
    int   gifQuality   = 80;   // 0–100, only used by GIF exporter
    int   webpQuality  = 80;   // 0–100, only used by WebP exporter
};

/// Abstract base class for format-specific exporters.
class Exporter : public QObject {
    Q_OBJECT

public:
    using QObject::QObject;
    virtual ~Exporter() = default;

    /// Export a sequence of RGBA frames to a file.
    /// @return true on success.
    virtual bool exportAnimation(const std::vector<Image>& frames,
                                 const ExportSettings& settings,
                                 const QString& outputPath) = 0;

signals:
    /// Emitted during encoding to report progress.
    void progressChanged(int current, int total);
};

} // namespace Img2Gif
