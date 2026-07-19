#include "ApngExporter.h"

#include <png.h>
#include <zlib.h>

#include <QFile>

#include <cstring>
#include <cstdio>
#include <vector>

namespace Img2Gif {

// ─────────────────────────────────────────────────────────────────────────────
// APNG chunk writing helpers
// ─────────────────────────────────────────────────────────────────────────────
//
// APNG extends PNG with three extra chunk types:
//   acTL — Animation Control (frame count, loop count)
//   fcTL — Frame Control (per-frame: size, offset, delay, disposal, blend)
//   fdAT — Frame Data (like IDAT but with a sequence number prefix)
//
// The first frame's image data goes into standard IDAT chunks (backward-
// compatible with non-APNG decoders).  Subsequent frames use fdAT.

namespace {

/// Write a raw chunk to a file.  Computes CRC automatically.
void writeChunk(FILE* fp, const char type[4], const uint8_t* data, uint32_t length) {
    // Length (big-endian)
    uint8_t lenBuf[4];
    lenBuf[0] = (length >> 24) & 0xFF;
    lenBuf[1] = (length >> 16) & 0xFF;
    lenBuf[2] = (length >>  8) & 0xFF;
    lenBuf[3] = (length      ) & 0xFF;
    fwrite(lenBuf, 1, 4, fp);

    // Type + Data
    fwrite(type, 1, 4, fp);
    if (data && length > 0)
        fwrite(data, 1, length, fp);

    // CRC over type + data
    unsigned long crc = crc32(0L, Z_NULL, 0);
    crc = crc32(crc, reinterpret_cast<const Bytef*>(type), 4);
    if (data && length > 0)
        crc = crc32(crc, data, length);

    uint8_t crcBuf[4];
    crcBuf[0] = (crc >> 24) & 0xFF;
    crcBuf[1] = (crc >> 16) & 0xFF;
    crcBuf[2] = (crc >>  8) & 0xFF;
    crcBuf[3] = (crc      ) & 0xFF;
    fwrite(crcBuf, 1, 4, fp);
}

void writeBE32(uint8_t* buf, uint32_t val) {
    buf[0] = (val >> 24) & 0xFF;
    buf[1] = (val >> 16) & 0xFF;
    buf[2] = (val >>  8) & 0xFF;
    buf[3] = (val      ) & 0xFF;
}

void writeBE16(uint8_t* buf, uint16_t val) {
    buf[0] = (val >> 8) & 0xFF;
    buf[1] = (val     ) & 0xFF;
}

/// Compress RGBA row data into a zlib-compressed buffer suitable for IDAT/fdAT.
/// Prepends a filter byte (0 = None) to each row.
std::vector<uint8_t> compressFrameData(const uint8_t* rgba, int w, int h) {
    // Prepare filtered data: each row gets a filter byte prefix (0 = None)
    size_t rowBytes = static_cast<size_t>(w) * 4;
    size_t filteredSize = static_cast<size_t>(h) * (1 + rowBytes);
    std::vector<uint8_t> filtered(filteredSize);

    for (int y = 0; y < h; ++y) {
        size_t offset = y * (1 + rowBytes);
        filtered[offset] = 0; // filter: None
        std::memcpy(&filtered[offset + 1], rgba + y * rowBytes, rowBytes);
    }

    // Compress with zlib
    uLong compBound = compressBound(static_cast<uLong>(filteredSize));
    std::vector<uint8_t> compressed(compBound);
    uLong compSize = compBound;
    compress2(compressed.data(), &compSize, filtered.data(),
              static_cast<uLong>(filteredSize), Z_DEFAULT_COMPRESSION);
    compressed.resize(compSize);
    return compressed;
}

} // anonymous namespace

// ─────────────────────────────────────────────────────────────────────────────

bool ApngExporter::exportAnimation(const std::vector<Image>& frames,
                                   const ExportSettings& settings,
                                   const QString& outputPath) {
    if (frames.empty()) return false;

    const int w = settings.width;
    const int h = settings.height;
    const int numFrames = static_cast<int>(frames.size());
    const int fps = settings.fps;

    // Delay as fraction: delay_num / delay_den seconds
    uint16_t delayNum = 1;
    uint16_t delayDen = static_cast<uint16_t>(fps);

    std::string pathStd = outputPath.toStdString();
    FILE* fp = fopen(pathStd.c_str(), "wb");
    if (!fp) return false;

    // ── PNG Signature ────────────────────────────────────────────────────
    const uint8_t signature[] = { 137, 80, 78, 71, 13, 10, 26, 10 };
    fwrite(signature, 1, 8, fp);

    // ── IHDR ─────────────────────────────────────────────────────────────
    {
        uint8_t ihdr[13];
        writeBE32(ihdr + 0, w);
        writeBE32(ihdr + 4, h);
        ihdr[8]  = 8;  // bit depth
        ihdr[9]  = 6;  // colour type: RGBA
        ihdr[10] = 0;  // compression method
        ihdr[11] = 0;  // filter method
        ihdr[12] = 0;  // interlace method
        writeChunk(fp, "IHDR", ihdr, 13);
    }

    // ── acTL (Animation Control) ─────────────────────────────────────────
    {
        uint8_t actl[8];
        writeBE32(actl + 0, numFrames);
        writeBE32(actl + 4, settings.loop ? 0 : 1); // 0 = infinite loop
        writeChunk(fp, "acTL", actl, 8);
    }

    uint32_t seqNum = 0; // sequence number counter

    // ── Write each frame ─────────────────────────────────────────────────
    for (int i = 0; i < numFrames; ++i) {
        const Image& frame = frames[i];
        Image resizedFrame;
        const uint8_t* pixelData;

        if (frame.width() != w || frame.height() != h) {
            resizedFrame = frame.resized(w, h);
            pixelData = resizedFrame.data();
        } else {
            pixelData = frame.data();
        }

        // Compress frame pixel data
        std::vector<uint8_t> compressed = compressFrameData(pixelData, w, h);

        // ── fcTL (Frame Control) ─────────────────────────────────────────
        {
            uint8_t fctl[26];
            writeBE32(fctl + 0,  seqNum++);          // sequence_number
            writeBE32(fctl + 4,  w);                  // width
            writeBE32(fctl + 8,  h);                  // height
            writeBE32(fctl + 12, 0);                  // x_offset
            writeBE32(fctl + 16, 0);                  // y_offset
            writeBE16(fctl + 20, delayNum);           // delay_num
            writeBE16(fctl + 22, delayDen);           // delay_den
            fctl[24] = 0;  // dispose_op: APNG_DISPOSE_OP_NONE
            fctl[25] = 0;  // blend_op:   APNG_BLEND_OP_SOURCE
            writeChunk(fp, "fcTL", fctl, 26);
        }

        if (i == 0) {
            // First frame: write as standard IDAT for backward compatibility
            writeChunk(fp, "IDAT", compressed.data(),
                       static_cast<uint32_t>(compressed.size()));
        } else {
            // Subsequent frames: write as fdAT with sequence number
            std::vector<uint8_t> fdatPayload(4 + compressed.size());
            writeBE32(fdatPayload.data(), seqNum++);
            std::memcpy(fdatPayload.data() + 4, compressed.data(), compressed.size());
            writeChunk(fp, "fdAT", fdatPayload.data(),
                       static_cast<uint32_t>(fdatPayload.size()));
        }

        emit progressChanged(i + 1, numFrames);
    }

    // ── IEND ─────────────────────────────────────────────────────────────
    writeChunk(fp, "IEND", nullptr, 0);

    fclose(fp);
    return true;
}

} // namespace Img2Gif
