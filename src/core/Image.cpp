#include "Image.h"

#include <QFile>
#include <cstring>
#include <cmath>
#include <algorithm>

// ── stb implementations (compiled once here) ─────────────────────────────────
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_RESIZE_IMPLEMENTATION
#include "stb_image_resize2.h"

#include <QImage>

namespace Img2Gif {

// ─────────────────────────────────────────────────────────────────────────────
// Construction
// ─────────────────────────────────────────────────────────────────────────────

Image::Image() = default;

Image::Image(int width, int height)
    : m_width(width)
    , m_height(height)
    , m_pixels(static_cast<size_t>(width) * height * 4, 0)
{}

Image Image::fromFile(const QString& path) {
    int w = 0, h = 0, channels = 0;
    std::string stdPath = path.toStdString();
    uint8_t* raw = stbi_load(stdPath.c_str(), &w, &h, &channels, 4); // force RGBA
    if (!raw) {
        // Fallback to QImage for formats stb_image doesn't support (e.g. GIF, WebP)
        QImage qimg(path);
        if (qimg.isNull()) return Image();
        
        qimg = qimg.convertToFormat(QImage::Format_RGBA8888);
        Image img(qimg.width(), qimg.height());
        std::memcpy(img.m_pixels.data(), qimg.constBits(), img.byteCount());
        return img;
    }

    Image img(w, h);
    std::memcpy(img.m_pixels.data(), raw, static_cast<size_t>(w) * h * 4);
    stbi_image_free(raw);
    return img;
}

Image Image::fromRGBA(const uint8_t* data, int width, int height) {
    Image img(width, height);
    std::memcpy(img.m_pixels.data(), data, static_cast<size_t>(width) * height * 4);
    return img;
}

// ─────────────────────────────────────────────────────────────────────────────
// Conversions
// ─────────────────────────────────────────────────────────────────────────────

QImage Image::toQImage() const {
    if (isNull()) return QImage();
    // QImage::Format_RGBA8888 matches our RGBA layout directly.
    return QImage(m_pixels.data(), m_width, m_height, stride(),
                  QImage::Format_RGBA8888);
}

// ─────────────────────────────────────────────────────────────────────────────
// Image operations
// ─────────────────────────────────────────────────────────────────────────────

Image Image::resized(int newWidth, int newHeight, ImageScaleMode mode) const {
    if (isNull() || newWidth <= 0 || newHeight <= 0) return Image();

    Image dst(newWidth, newHeight);

    if (mode == ImageScaleMode::Stretch) {
        stbir_resize_uint8_linear(
            m_pixels.data(), m_width, m_height, stride(),
            dst.m_pixels.data(), newWidth, newHeight, dst.stride(),
            STBIR_RGBA
        );
    } else {
        float aspectSrc = static_cast<float>(m_width) / m_height;
        float aspectDst = static_cast<float>(newWidth) / newHeight;
        
        int drawW = newWidth;
        int drawH = newHeight;
        
        if ((mode == ImageScaleMode::Fit && aspectSrc > aspectDst) ||
            (mode == ImageScaleMode::Crop && aspectSrc < aspectDst)) {
            drawW = newWidth;
            drawH = static_cast<int>(std::round(newWidth / aspectSrc));
        } else {
            drawH = newHeight;
            drawW = static_cast<int>(std::round(newHeight * aspectSrc));
        }
        
        int xOffset = (newWidth - drawW) / 2;
        int yOffset = (newHeight - drawH) / 2;
        
        Image temp(drawW, drawH);
        stbir_resize_uint8_linear(
            m_pixels.data(), m_width, m_height, stride(),
            temp.m_pixels.data(), drawW, drawH, temp.stride(),
            STBIR_RGBA
        );
        
        if (mode == ImageScaleMode::Fit) {
            dst.fill(0, 0, 0, 255); // Black bars
            for (int y = 0; y < drawH; ++y) {
                std::memcpy(dst.m_pixels.data() + ((yOffset + y) * newWidth + xOffset) * 4,
                            temp.m_pixels.data() + (y * drawW) * 4,
                            drawW * 4);
            }
        } else {
            // Crop: temp is larger, xOffset and yOffset are <= 0
            for (int y = 0; y < newHeight; ++y) {
                std::memcpy(dst.m_pixels.data() + (y * newWidth) * 4,
                            temp.m_pixels.data() + ((y - yOffset) * drawW - xOffset) * 4,
                            newWidth * 4);
            }
        }
    }

    return dst;
}

void Image::fill(uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    for (size_t i = 0; i < m_pixels.size(); i += 4) {
        m_pixels[i + 0] = r;
        m_pixels[i + 1] = g;
        m_pixels[i + 2] = b;
        m_pixels[i + 3] = a;
    }
}

void Image::clear() {
    std::memset(m_pixels.data(), 0, m_pixels.size());
}

void Image::compositeOver(const Image& src, uint8_t alpha, int xOffset, int yOffset) {
    if (src.isNull() || isNull()) return;

    int srcW = src.m_width;
    int srcH = src.m_height;

    for (int y = 0; y < srcH; ++y) {
        int dstY = y + yOffset;
        if (dstY < 0 || dstY >= m_height) continue;

        for (int x = 0; x < srcW; ++x) {
            int dstX = x + xOffset;
            if (dstX < 0 || dstX >= m_width) continue;

            size_t srcIdx = (y * srcW + x) * 4;
            size_t dstIdx = (dstY * m_width + dstX) * 4;

            int sa = (static_cast<int>(src.m_pixels[srcIdx + 3]) * alpha) / 255;
            if (sa == 0) continue;

            int invSa = 255 - sa;

            for (int c = 0; c < 3; ++c) {
                m_pixels[dstIdx + c] = static_cast<uint8_t>(
                    (static_cast<int>(src.m_pixels[srcIdx + c]) * sa +
                     static_cast<int>(m_pixels[dstIdx + c])     * invSa) / 255
                );
            }
            m_pixels[dstIdx + 3] = static_cast<uint8_t>(
                sa + (static_cast<int>(m_pixels[dstIdx + 3]) * invSa) / 255
            );
        }
    }
}

// ── Bilinear sub-region sampling ─────────────────────────────────────────────

namespace {

inline void sampleBilinear(const uint8_t* src, int srcW, int srcH,
                           float fx, float fy,
                           uint8_t* out) {
    // Clamp coordinates
    fx = std::clamp(fx, 0.0f, static_cast<float>(srcW - 1));
    fy = std::clamp(fy, 0.0f, static_cast<float>(srcH - 1));

    int x0 = static_cast<int>(fx);
    int y0 = static_cast<int>(fy);
    int x1 = std::min(x0 + 1, srcW - 1);
    int y1 = std::min(y0 + 1, srcH - 1);
    float dx = fx - x0;
    float dy = fy - y0;

    const uint8_t* p00 = src + (y0 * srcW + x0) * 4;
    const uint8_t* p10 = src + (y0 * srcW + x1) * 4;
    const uint8_t* p01 = src + (y1 * srcW + x0) * 4;
    const uint8_t* p11 = src + (y1 * srcW + x1) * 4;

    for (int c = 0; c < 4; ++c) {
        float top    = p00[c] * (1.0f - dx) + p10[c] * dx;
        float bottom = p01[c] * (1.0f - dx) + p11[c] * dx;
        out[c] = static_cast<uint8_t>(std::clamp(top * (1.0f - dy) + bottom * dy, 0.0f, 255.0f));
    }
}

} // anonymous namespace

Image Image::sampleRegion(float srcX, float srcY, float srcW, float srcH,
                          int outW, int outH) const {
    if (isNull() || outW <= 0 || outH <= 0) return Image();

    Image dst(outW, outH);
    for (int y = 0; y < outH; ++y) {
        for (int x = 0; x < outW; ++x) {
            float fx = srcX + (static_cast<float>(x) / outW) * srcW;
            float fy = srcY + (static_cast<float>(y) / outH) * srcH;
            sampleBilinear(m_pixels.data(), m_width, m_height, fx, fy,
                           dst.m_pixels.data() + (y * outW + x) * 4);
        }
    }
    return dst;
}

// ── Rotation ─────────────────────────────────────────────────────────────────

Image Image::rotated(float angleDeg) const {
    if (isNull()) return Image();

    Image dst(m_width, m_height);
    dst.clear(); // transparent black

    const float cx = m_width  / 2.0f;
    const float cy = m_height / 2.0f;
    const float rad = angleDeg * (3.14159265358979f / 180.0f);
    const float cosA = std::cos(-rad); // inverse rotation for sampling
    const float sinA = std::sin(-rad);

    for (int y = 0; y < m_height; ++y) {
        for (int x = 0; x < m_width; ++x) {
            // Map destination pixel back to source via inverse rotation
            float dx = x - cx;
            float dy = y - cy;
            float sx = dx * cosA - dy * sinA + cx;
            float sy = dx * sinA + dy * cosA + cy;

            if (sx >= 0 && sx < m_width && sy >= 0 && sy < m_height) {
                sampleBilinear(m_pixels.data(), m_width, m_height, sx, sy,
                               dst.m_pixels.data() + (y * m_width + x) * 4);
            }
        }
    }
    return dst;
}

} // namespace Img2Gif
