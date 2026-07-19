#include "GifExporter.h"

#include <gifski.h>

#include <QFile>
#include <QByteArray>
#include <QString>

#include <vector>

namespace Img2Gif {

bool GifExporter::exportAnimation(const std::vector<Image>& frames,
                                  const ExportSettings& settings,
                                  const QString& outputPath) {
    if (frames.empty()) return false;

    const int w = settings.width;
    const int h = settings.height;
    const int numFrames = static_cast<int>(frames.size());

    GifskiSettings gifskiOpts = {0};
    gifskiOpts.width = w;
    gifskiOpts.height = h;
    gifskiOpts.quality = settings.gifQuality;
    gifskiOpts.fast = false; // We use high-quality by default as requested
    gifskiOpts.repeat = settings.loop ? 0 : -1; // 0 for infinite loop, -1 for no loop

    gifski* g = gifski_new(&gifskiOpts);
    if (!g) return false;

    QByteArray pathUtf8 = outputPath.toUtf8();
    GifskiError err = gifski_set_file_output(g, pathUtf8.constData());
    if (err != GIFSKI_OK) {
        gifski_finish(g);
        return false;
    }

    for (int i = 0; i < numFrames; ++i) {
        const Image& frame = frames[i];

        const uint8_t* pixelData;
        Image resizedFrame;
        if (frame.width() != w || frame.height() != h) {
            resizedFrame = frame.resized(w, h);
            pixelData = resizedFrame.data();
        } else {
            pixelData = frame.data();
        }

        double pts = static_cast<double>(i) / settings.fps;

        err = gifski_add_frame_rgba(g, i, w, h, pixelData, pts);
        if (err != GIFSKI_OK) {
            break;
        }

        emit progressChanged(i + 1, numFrames);
    }

    err = gifski_finish(g);
    return (err == GIFSKI_OK);
}

} // namespace Img2Gif

