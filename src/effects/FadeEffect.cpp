#include "FadeEffect.h"

#include <algorithm>

namespace Img2Gif {

void FadeInEffect::apply(Image& target, const Image& source,
                         float t, EasingType easing) const {
    float et = applyEasing(t, easing);
    uint8_t alpha = static_cast<uint8_t>(std::clamp(et * 255.0f, 0.0f, 255.0f));

    target.clear();
    target.compositeOver(source, alpha);
}

void FadeOutEffect::apply(Image& target, const Image& source,
                          float t, EasingType easing) const {
    float et = applyEasing(t, easing);
    uint8_t alpha = static_cast<uint8_t>(std::clamp((1.0f - et) * 255.0f, 0.0f, 255.0f));

    target.clear();
    target.compositeOver(source, alpha);
}

} // namespace Img2Gif
