#include "GifExporter.h"

#include <libimagequant.h>
#include <cgif.h>

#include <QFile>

#include <vector>
#include <cstring>
#include <memory>
#include <future>
#include <thread>
#include <algorithm>

namespace Img2Gif {

struct QuantizedFrame {
    std::vector<uint8_t> indexed;
    std::vector<uint8_t> palette; // flat RGB, 256*3
    int numColors = 0;
    bool ok = false;
};

static QuantizedFrame quantizeFrame(const Image& frame, int w, int h,
                                    int liqMinQ, int liqMaxQ) {
    QuantizedFrame result;

    const uint8_t* pixelData;
    Image resizedFrame;
    if (frame.width() != w || frame.height() != h) {
        resizedFrame = frame.resized(w, h);
        pixelData = resizedFrame.data();
    } else {
        pixelData = frame.data();
    }

    liq_attr* attr = liq_attr_create();
    liq_set_quality(attr, liqMinQ, liqMaxQ);
    liq_set_max_colors(attr, 256);

    liq_image* liqImg = liq_image_create_rgba(attr, pixelData, w, h, 0);
    if (!liqImg) {
        liq_attr_destroy(attr);
        return result;
    }

    liq_result* liqRes = nullptr;
    liq_error err = liq_image_quantize(liqImg, attr, &liqRes);
    if (err != LIQ_OK) {
        liq_set_quality(attr, 0, 100);
        err = liq_image_quantize(liqImg, attr, &liqRes);
        if (err != LIQ_OK) {
            liq_image_destroy(liqImg);
            liq_attr_destroy(attr);
            return result;
        }
    }

    liq_set_dithering_level(liqRes, 1.0f);

    size_t pixelCount = static_cast<size_t>(w) * h;
    result.indexed.resize(pixelCount);
    liq_write_remapped_image(liqRes, liqImg, result.indexed.data(), pixelCount);

    const liq_palette* palette = liq_get_palette(liqRes);
    result.numColors = palette->count;
    result.palette.resize(256 * 3, 0);
    for (int c = 0; c < result.numColors; ++c) {
        result.palette[c * 3 + 0] = palette->entries[c].r;
        result.palette[c * 3 + 1] = palette->entries[c].g;
        result.palette[c * 3 + 2] = palette->entries[c].b;
    }

    liq_result_destroy(liqRes);
    liq_image_destroy(liqImg);
    liq_attr_destroy(attr);

    result.ok = true;
    return result;
}

bool GifExporter::exportAnimation(const std::vector<Image>& frames,
                                  const ExportSettings& settings,
                                  const QString& outputPath) {
    if (frames.empty()) return false;

    const int w = settings.width;
    const int h = settings.height;
    const int numFrames = static_cast<int>(frames.size());
    const int delayCs = std::max(1, static_cast<int>(100.0f / settings.fps));

    int liqMinQ = std::max(0, settings.gifQuality - 30);
    int liqMaxQ = settings.gifQuality;

    // ── Phase 1: Parallel quantization across all CPU cores ──────────────
    const int maxThreads = std::max(1, static_cast<int>(std::thread::hardware_concurrency()));

    std::vector<QuantizedFrame> quantized(numFrames);
    std::vector<std::future<void>> futures;
    futures.reserve(numFrames);

    for (int i = 0; i < numFrames; ++i) {
        futures.push_back(std::async(std::launch::async,
            [&frames, &quantized, i, w, h, liqMinQ, liqMaxQ]() {
                quantized[i] = quantizeFrame(frames[i], w, h, liqMinQ, liqMaxQ);
            }
        ));
    }

    // Wait for all quantization jobs and report progress
    for (int i = 0; i < numFrames; ++i) {
        futures[i].get();
        emit progressChanged(i + 1, numFrames);
    }

    // ── Phase 2: Sequential GIF assembly (cgif is not thread-safe) ──────
    CGIF_Config gifConfig;
    std::memset(&gifConfig, 0, sizeof(gifConfig));

    std::string pathStd = outputPath.toStdString();
    gifConfig.path            = pathStd.c_str();
    gifConfig.width           = static_cast<uint16_t>(w);
    gifConfig.height          = static_cast<uint16_t>(h);
    gifConfig.attrFlags       = CGIF_ATTR_IS_ANIMATED;
    gifConfig.genFlags        = 0;
    gifConfig.numLoops        = settings.loop ? CGIF_INFINITE_LOOP : 1;

    CGIF* gif = cgif_newgif(&gifConfig);
    if (!gif) return false;

    for (int i = 0; i < numFrames; ++i) {
        if (!quantized[i].ok) {
            cgif_close(gif);
            return false;
        }

        CGIF_FrameConfig frameConfig;
        std::memset(&frameConfig, 0, sizeof(frameConfig));
        frameConfig.pImageData    = quantized[i].indexed.data();
        frameConfig.pLocalPalette = quantized[i].palette.data();
        frameConfig.numLocalPaletteEntries = 256;
        frameConfig.delay         = static_cast<uint16_t>(delayCs);
        frameConfig.attrFlags     = CGIF_FRAME_ATTR_USE_LOCAL_TABLE;
        frameConfig.genFlags      = CGIF_FRAME_GEN_USE_TRANSPARENCY |
                                    CGIF_FRAME_GEN_USE_DIFF_WINDOW;

        cgif_addframe(gif, &frameConfig);
    }

    int result = cgif_close(gif);
    return (result == CGIF_OK);
}

} // namespace Img2Gif

