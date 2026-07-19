#pragma once

#include <QString>
#include <QStringList>

namespace Img2Gif {

class MediaExtractor {
public:
    static bool isVideo(const QString& path);
    static bool isGifOrWebp(const QString& path);
    
    // Extracts frames to tempDir. Returns a list of absolute paths to the extracted PNG frames.
    static QStringList extractFrames(const QString& path, const QString& tempDir, int targetFps);
};

} // namespace Img2Gif
