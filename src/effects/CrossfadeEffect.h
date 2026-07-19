#pragma once

#include "Effect.h"

namespace Img2Gif {

/// Crossfade: blends between two images.
class CrossfadeEffect : public TransitionEffect {
public:
    void apply(Image& target, const Image& from, const Image& to,
               float t, EasingType easing) const override;
};

} // namespace Img2Gif
