#pragma once

#include "Exporter.h"

namespace Img2Gif {

/// APNG exporter using libpng directly.
/// Writes the APNG-specific chunks (acTL, fcTL, fdAT) alongside standard PNG.
class ApngExporter : public Exporter {
    Q_OBJECT

public:
    using Exporter::Exporter;

    bool exportAnimation(const std::vector<Image>& frames,
                         const ExportSettings& settings,
                         const QString& outputPath) override;
};

} // namespace Img2Gif
