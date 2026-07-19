#include "WebPExporter.h"

#include <webp/encode.h>
#include <webp/mux.h>

#include <QFile>

#include <cstring>
#include <vector>

namespace Img2Gif {

bool WebPExporter::exportAnimation(const std::vector<Image>& frames,
                                   const ExportSettings& settings,
                                   const QString& outputPath) {
    if (frames.empty()) return false;

    const int w = settings.width;
    const int h = settings.height;
    const int numFrames = static_cast<int>(frames.size());
    const int frameDurationMs = std::max(1, static_cast<int>(1000.0f / settings.fps));

    // ── Create animated WebP encoder ─────────────────────────────────────
    WebPAnimEncoderOptions encOptions;
    WebPAnimEncoderOptionsInit(&encOptions);
    encOptions.anim_params.loop_count = settings.loop ? 0 : 1;

    WebPAnimEncoder* enc = WebPAnimEncoderNew(w, h, &encOptions);
    if (!enc) return false;

    // ── Add each frame ───────────────────────────────────────────────────
    int timestampMs = 0;
    for (int i = 0; i < numFrames; ++i) {
        const Image& frame = frames[i];

        // Ensure correct dimensions
        Image resizedFrame;
        const uint8_t* pixelData;
        int stride;
        if (frame.width() != w || frame.height() != h) {
            resizedFrame = frame.resized(w, h);
            pixelData = resizedFrame.data();
            stride = resizedFrame.stride();
        } else {
            pixelData = frame.data();
            stride = frame.stride();
        }

        // Configure encoding (lossless only if quality is 100)
        WebPConfig config;
        WebPConfigInit(&config);
        config.lossless = (settings.webpQuality == 100) ? 1 : 0;
        config.quality  = static_cast<float>(settings.webpQuality);

        // Create WebP picture from RGBA data
        WebPPicture pic;
        WebPPictureInit(&pic);
        pic.use_argb = 1;
        pic.width    = w;
        pic.height   = h;

        if (!WebPPictureImportRGBA(&pic, pixelData, stride)) {
            WebPPictureFree(&pic);
            WebPAnimEncoderDelete(enc);
            return false;
        }

        if (!WebPAnimEncoderAdd(enc, &pic, timestampMs, &config)) {
            WebPPictureFree(&pic);
            WebPAnimEncoderDelete(enc);
            return false;
        }

        WebPPictureFree(&pic);
        timestampMs += frameDurationMs;

        emit progressChanged(i + 1, numFrames);
    }

    // Signal end of frames
    WebPAnimEncoderAdd(enc, nullptr, timestampMs, nullptr);

    // ── Assemble the animation ───────────────────────────────────────────
    WebPData webpData;
    WebPDataInit(&webpData);
    if (!WebPAnimEncoderAssemble(enc, &webpData)) {
        WebPAnimEncoderDelete(enc);
        return false;
    }
    WebPAnimEncoderDelete(enc);

    // ── Write to file ────────────────────────────────────────────────────
    QFile file(outputPath);
    if (!file.open(QIODevice::WriteOnly)) {
        WebPDataClear(&webpData);
        return false;
    }
    file.write(reinterpret_cast<const char*>(webpData.bytes),
               static_cast<qint64>(webpData.size));
    file.close();

    WebPDataClear(&webpData);
    return true;
}

} // namespace Img2Gif
