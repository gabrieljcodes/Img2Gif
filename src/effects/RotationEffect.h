#pragma once

#include "Effect.h"

namespace Img2Gif {

/// Rotation effect: rotates the image around its centre over time.
class RotationEffect : public Effect {
public:
    /// @param startDeg  Rotation angle at t=0 (degrees).
    /// @param endDeg    Rotation angle at t=1 (degrees).
    explicit RotationEffect(float startDeg = 0.0f, float endDeg = 15.0f);

    void apply(Image& target, const Image& source,
               float t, EasingType easing) const override;

private:
    float m_startDeg;
    float m_endDeg;
};

} // namespace Img2Gif
