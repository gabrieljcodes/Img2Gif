#pragma once

#include "Effect.h"

namespace Img2Gif {

/// Fade In: image appears from transparent to fully opaque.
class FadeInEffect : public Effect {
public:
    void apply(Image& target, const Image& source,
               float t, EasingType easing) const override;
};

/// Fade Out: image goes from fully opaque to transparent.
class FadeOutEffect : public Effect {
public:
    void apply(Image& target, const Image& source,
               float t, EasingType easing) const override;
};

} // namespace Img2Gif
