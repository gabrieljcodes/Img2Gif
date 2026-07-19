#pragma once

#include "Exporter.h"

namespace Img2Gif {

/// High-quality GIF exporter using libimagequant for color quantization
/// and cgif for LZW encoding.
class GifExporter : public Exporter {
    Q_OBJECT

public:
    using Exporter::Exporter;

    bool exportAnimation(const std::vector<Image>& frames,
                         const ExportSettings& settings,
                         const QString& outputPath) override;
};

} // namespace Img2Gif
