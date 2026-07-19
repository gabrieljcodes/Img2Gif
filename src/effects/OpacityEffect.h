#pragma once

#include "Effect.h"

namespace Img2Gif {

/// Opacity animation: interpolates global alpha from a start to an end value.
class OpacityEffect : public Effect {
public:
    /// @param startAlpha  Alpha at t=0 [0, 255].
    /// @param endAlpha    Alpha at t=1 [0, 255].
    explicit OpacityEffect(uint8_t startAlpha = 0, uint8_t endAlpha = 255);

    void apply(Image& target, const Image& source,
               float t, EasingType easing) const override;

private:
    uint8_t m_startAlpha;
    uint8_t m_endAlpha;
};

} // namespace Img2Gif
