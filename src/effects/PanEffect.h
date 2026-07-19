#pragma once

#include "Effect.h"

namespace Img2Gif {

/// Pan effect: slides the viewport across the image.
class PanEffect : public Effect {
public:
    enum class Direction { Left, Right, Up, Down };

    explicit PanEffect(Direction dir = Direction::Left);

    void apply(Image& target, const Image& source,
               float t, EasingType easing) const override;

private:
    Direction m_direction;
    float m_panAmount = 0.15f; // fraction of image dimension to pan
};

} // namespace Img2Gif
