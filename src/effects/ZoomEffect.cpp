#include "ZoomEffect.h"

#include <algorithm>
#include <cmath>

namespace Img2Gif {

ZoomEffect::ZoomEffect(Direction dir)
    : m_direction(dir)
{
    if (dir == Direction::In) {
        m_startScale = 1.0f;
        m_endScale   = 1.20f;
    } else {
        m_startScale = 1.20f;
        m_endScale   = 1.0f;
    }
}

void ZoomEffect::apply(Image& target, const Image& source,
                       float t, EasingType easing) const {
    float et = applyEasing(t, easing);

    // Interpolate scale
    float scale = m_startScale + (m_endScale - m_startScale) * et;
    scale = std::max(scale, 0.01f);

    // Compute the visible sub-rectangle of the source image.
    // The viewport is centred: as we zoom in, the visible area shrinks.
    float srcW = source.width()  / scale;
    float srcH = source.height() / scale;
    float srcX = (source.width()  - srcW) / 2.0f;
    float srcY = (source.height() - srcH) / 2.0f;

    Image zoomed = source.sampleRegion(srcX, srcY, srcW, srcH,
                                       target.width(), target.height());

    // Copy into target
    if (zoomed.width() == target.width() && zoomed.height() == target.height()) {
        std::memcpy(target.data(), zoomed.data(), target.byteCount());
    }
}

} // namespace Img2Gif
