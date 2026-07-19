#pragma once

#include "Exporter.h"

namespace Img2Gif {

/// Animated WebP exporter using libwebp (lossless mode).
class WebPExporter : public Exporter {
    Q_OBJECT

public:
    using Exporter::Exporter;

    bool exportAnimation(const std::vector<Image>& frames,
                         const ExportSettings& settings,
                         const QString& outputPath) override;
};

} // namespace Img2Gif
