#include "RotationEffect.h"

#include <cstring>

namespace Img2Gif {

RotationEffect::RotationEffect(float startDeg, float endDeg)
    : m_startDeg(startDeg)
    , m_endDeg(endDeg)
{}

void RotationEffect::apply(Image& target, const Image& source,
                           float t, EasingType easing) const {
    float et = applyEasing(t, easing);
    float angle = m_startDeg + (m_endDeg - m_startDeg) * et;

    // Resize source to match target if needed
    Image src = (source.width() == target.width() && source.height() == target.height())
                    ? source : source.resized(target.width(), target.height());

    Image rotated = src.rotated(angle);

    if (rotated.width() == target.width() && rotated.height() == target.height()) {
        std::memcpy(target.data(), rotated.data(), target.byteCount());
    }
}

} // namespace Img2Gif
