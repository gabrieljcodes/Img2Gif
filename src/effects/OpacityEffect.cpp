#include "OpacityEffect.h"

#include <algorithm>

namespace Img2Gif {

OpacityEffect::OpacityEffect(uint8_t startAlpha, uint8_t endAlpha)
    : m_startAlpha(startAlpha)
    , m_endAlpha(endAlpha)
{}

void OpacityEffect::apply(Image& target, const Image& source,
                          float t, EasingType easing) const {
    float et = applyEasing(t, easing);
    float alphaF = m_startAlpha + (static_cast<float>(m_endAlpha) - m_startAlpha) * et;
    uint8_t alpha = static_cast<uint8_t>(std::clamp(alphaF, 0.0f, 255.0f));

    target.clear();
    target.compositeOver(source, alpha);
}

} // namespace Img2Gif
