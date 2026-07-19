#include "CrossfadeEffect.h"

#include <cstring>
#include <algorithm>

namespace Img2Gif {

void CrossfadeEffect::apply(Image& target, const Image& from, const Image& to,
                            float t, EasingType easing) const {
    float et = applyEasing(t, easing);
    et = std::clamp(et, 0.0f, 1.0f);

    const int w = target.width();
    const int h = target.height();

    // Resize sources to match target if needed
    Image srcA = (from.width() == w && from.height() == h)
                     ? from : from.resized(w, h);
    Image srcB = (to.width() == w && to.height() == h)
                     ? to : to.resized(w, h);

    uint8_t* dst       = target.data();
    const uint8_t* pA  = srcA.data();
    const uint8_t* pB  = srcB.data();

    const size_t count = static_cast<size_t>(w) * h * 4;
    for (size_t i = 0; i < count; ++i) {
        dst[i] = static_cast<uint8_t>(
            pA[i] * (1.0f - et) + pB[i] * et + 0.5f
        );
    }
}

} // namespace Img2Gif
