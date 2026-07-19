#pragma once

#include "Effect.h"

namespace Img2Gif {

class SlideTransition : public TransitionEffect {
public:
    enum class Direction {
        Left,
        Right,
        Up,
        Down
    };

    explicit SlideTransition(Direction dir);

    void apply(Image& target, const Image& sourceA, const Image& sourceB,
               float t, EasingType easing) const override;

private:
    Direction m_direction;
};

} // namespace Img2Gif
