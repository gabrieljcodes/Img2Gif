#pragma once

#include "Effect.h"

namespace Img2Gif {

/// Ken Burns zoom effect.  Slowly zooms into or out of the image.
class ZoomEffect : public Effect {
public:
    enum class Direction { In, Out };

    explicit ZoomEffect(Direction dir = Direction::In);

    void apply(Image& target, const Image& source,
               float t, EasingType easing) const override;

private:
    Direction m_direction;
    // Zoom range: at t=0 the image is at startScale, at t=1 at endScale.
    float m_startScale = 1.0f;
    float m_endScale   = 1.15f;
};

} // namespace Img2Gif
