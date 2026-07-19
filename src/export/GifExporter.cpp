#include "GifExporter.h"

#include <libimagequant.h>
#include <cgif.h>

#include <QFile>

#include <vector>
#include <cstring>
#include <memory>

namespace Img2Gif {

bool GifExporter::exportAnimation(const std::vector<Image>& frames,
                                  const ExportSettings& settings,
                                  const QString& outputPath) {
    if (frames.empty()) return false;

    const int w = settings.width;
    const int h = settings.height;
    const int numFrames = static_cast<int>(frames.size());
    const int delayCs = std::max(1, static_cast<int>(100.0f / settings.fps)); // centiseconds

    // ── Create cgif encoder ──────────────────────────────────────────────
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

    // ── Map quality (0-100) to libimagequant range ───────────────────────
    // libimagequant quality: min_quality to max_quality (0-100).
    // Higher = better quality, bigger file.
    int liqMinQ = std::max(0,  settings.gifQuality - 30);
    int liqMaxQ = settings.gifQuality;

    // ── Keep frame data alive for cgif ───────────────────────────────────
    // cgif_addframe keeps pointers to pImageData and pLocalPalette if
    // transparency/diff optimization is enabled. They must outlive cgif_close.
    std::vector<std::vector<uint8_t>> allFramesIndexed;
    std::vector<std::vector<uint8_t>> allFramesPalettes;
    allFramesIndexed.reserve(numFrames);
    allFramesPalettes.reserve(numFrames);

    // ── Quantize and encode each frame ───────────────────────────────────
    for (int i = 0; i < numFrames; ++i) {
        const Image& frame = frames[i];

        // Ensure frame matches output dimensions
        Image resizedFrame;
        const uint8_t* pixelData;
        if (frame.width() != w || frame.height() != h) {
            resizedFrame = frame.resized(w, h);
            pixelData = resizedFrame.data();
        } else {
            pixelData = frame.data();
        }

        // ── libimagequant: quantize RGBA → 256-colour palette ────────────
        liq_attr* attr = liq_attr_create();
        liq_set_quality(attr, liqMinQ, liqMaxQ);
        liq_set_max_colors(attr, 256);

        liq_image* liqImg = liq_image_create_rgba(attr, pixelData, w, h, 0);
        if (!liqImg) {
            liq_attr_destroy(attr);
            cgif_close(gif);
            return false;
        }

        liq_result* liqRes = nullptr;
        liq_error err = liq_image_quantize(liqImg, attr, &liqRes);
        if (err != LIQ_OK) {
            // Fall back to lower quality
            liq_set_quality(attr, 0, 100);
            err = liq_image_quantize(liqImg, attr, &liqRes);
            if (err != LIQ_OK) {
                liq_image_destroy(liqImg);
                liq_attr_destroy(attr);
                cgif_close(gif);
                return false;
            }
        }

        // Enable Floyd-Steinberg dithering
        liq_set_dithering_level(liqRes, 1.0f);

        // Get quantized indexed pixels
        size_t pixelCount = static_cast<size_t>(w) * h;
        allFramesIndexed.emplace_back(pixelCount);
        auto& indexed = allFramesIndexed.back();
        liq_write_remapped_image(liqRes, liqImg, indexed.data(), pixelCount);

        // Get palette
        const liq_palette* palette = liq_get_palette(liqRes);

        // ── Convert palette for cgif ─────────────────────────────────────
        // cgif expects RGB palette as flat array: [R0,G0,B0, R1,G1,B1, ...]
        int numColors = palette->count;
        allFramesPalettes.emplace_back(256 * 3, 0);
        auto& cgifPalette = allFramesPalettes.back();
        for (int c = 0; c < numColors; ++c) {
            cgifPalette[c * 3 + 0] = palette->entries[c].r;
            cgifPalette[c * 3 + 1] = palette->entries[c].g;
            cgifPalette[c * 3 + 2] = palette->entries[c].b;
        }

        // ── Add frame to cgif ────────────────────────────────────────────
        CGIF_FrameConfig frameConfig;
        std::memset(&frameConfig, 0, sizeof(frameConfig));
        frameConfig.pImageData    = indexed.data();
        frameConfig.pLocalPalette = cgifPalette.data();
        frameConfig.numLocalPaletteEntries = 256;
        frameConfig.delay         = static_cast<uint16_t>(delayCs);
        frameConfig.attrFlags     = CGIF_FRAME_ATTR_USE_LOCAL_TABLE;
        frameConfig.genFlags      = CGIF_FRAME_GEN_USE_TRANSPARENCY |
                                    CGIF_FRAME_GEN_USE_DIFF_WINDOW;

        cgif_addframe(gif, &frameConfig);

        // Cleanup libimagequant resources
        liq_result_destroy(liqRes);
        liq_image_destroy(liqImg);
        liq_attr_destroy(attr);

        emit progressChanged(i + 1, numFrames);
    }

    // ── Finalize GIF ─────────────────────────────────────────────────────
    int result = cgif_close(gif);
    return (result == CGIF_OK);
}

} // namespace Img2Gif
