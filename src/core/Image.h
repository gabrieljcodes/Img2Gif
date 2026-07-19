#pragma once

#include <QImage>
#include <QString>

#include <cstdint>
#include <memory>
#include <vector>

namespace Img2Gif {

enum class ImageScaleMode {
    Fit,     // Keep aspect ratio, pad with black bars
    Stretch, // Ignore aspect ratio, stretch to fill
    Crop     // Keep aspect ratio, crop to fill (Zoom)
};

/// A 32-bit RGBA image buffer used as the internal representation throughout
/// the rendering pipeline.  Owns its pixel data.
class Image {
public:
    Image();
    Image(int width, int height);

    /// Load from a file on disk (PNG, JPG, BMP, TGA, etc.).
    static Image fromFile(const QString& path);

    /// Create from raw RGBA data (copies the buffer).
    static Image fromRGBA(const uint8_t* data, int width, int height);

    // ── accessors ──────────────────────────────────────────────────────

    int  width()  const { return m_width; }
    int  height() const { return m_height; }
    bool isNull() const { return m_pixels.empty(); }

    /// Raw pointer to RGBA pixels (row-major, top-left origin).
    uint8_t*       data()       { return m_pixels.data(); }
    const uint8_t* data() const { return m_pixels.data(); }

    /// Stride in bytes (= width * 4).
    int stride() const { return m_width * 4; }

    /// Total byte count of the pixel buffer.
    size_t byteCount() const { return m_pixels.size(); }

    // ── conversions ────────────────────────────────────────────────────

    /// Convert to a QImage (shares data — the Image must outlive the QImage).
    QImage toQImage() const;

    // ── image operations ───────────────────────────────────────────────

    /// Return a resized copy using high-quality filtering.
    Image resized(int newWidth, int newHeight, ImageScaleMode mode = ImageScaleMode::Stretch) const;

    /// Fill the entire image with a solid RGBA colour.
    void fill(uint8_t r, uint8_t g, uint8_t b, uint8_t a);

    /// Clear to fully transparent black.
    void clear();

    /// Composite `src` over this image at (xOffset, yOffset) with a global alpha multiplier
    /// in [0, 255].
    void compositeOver(const Image& src, uint8_t alpha = 255, int xOffset = 0, int yOffset = 0);

    /// Extract a sub-rectangle from the image using bilinear interpolation.
    /// Coordinates are in floating-point pixels.  The result is resized to
    /// `outW × outH`.
    Image sampleRegion(float srcX, float srcY, float srcW, float srcH,
                       int outW, int outH) const;

    /// Apply a 2-D affine rotation around the image centre and return a new
    /// image of the same dimensions.  `angleDeg` is in degrees.
    Image rotated(float angleDeg) const;

private:
    int                  m_width  = 0;
    int                  m_height = 0;
    std::vector<uint8_t> m_pixels;   // RGBA, row-major
};

} // namespace Img2Gif
