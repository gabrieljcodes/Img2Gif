#pragma once

#include "Effect.h"

namespace Img2Gif {

class ZoomTransition : public TransitionEffect {
public:
    enum class Direction {
        In,
        Out
    };

    explicit ZoomTransition(Direction dir);

    void apply(Image& target, const Image& sourceA, const Image& sourceB,
               float t, EasingType easing) const override;

private:
    Direction m_direction;
};

} // namespace Img2Gif
