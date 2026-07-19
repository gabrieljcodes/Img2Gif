#include "SlideTransition.h"

#include <cmath>
#include <algorithm>

namespace Img2Gif {

SlideTransition::SlideTransition(Direction dir)
    : m_direction(dir)
{}

void SlideTransition::apply(Image& target, const Image& sourceA, const Image& sourceB,
                            float t, EasingType easing) const {
    float et = applyEasing(t, easing);

    int w = target.width();
    int h = target.height();

    // Fill target with black
    target.fill(0, 0, 0, 255);

    int offsetX_A = 0;
    int offsetY_A = 0;
    int offsetX_B = 0;
    int offsetY_B = 0;

    switch (m_direction) {
    case Direction::Left:
        offsetX_A = static_cast<int>(-w * et);
        offsetX_B = static_cast<int>(w * (1.0f - et));
        break;
    case Direction::Right:
        offsetX_A = static_cast<int>(w * et);
        offsetX_B = static_cast<int>(-w * (1.0f - et));
        break;
    case Direction::Up:
        offsetY_A = static_cast<int>(-h * et);
        offsetY_B = static_cast<int>(h * (1.0f - et));
        break;
    case Direction::Down:
        offsetY_A = static_cast<int>(h * et);
        offsetY_B = static_cast<int>(-h * (1.0f - et));
        break;
    }

    // Since sourceA and sourceB might be the same size as target or different,
    // we assume they are already the correct size (m_model->outputWidth(), outputHeight()).
    // If not, drawing them at offsets handles clipping correctly.

    // For Image A
    if (offsetX_A > -w && offsetX_A < w && offsetY_A > -h && offsetY_A < h) {
        if (!sourceA.isNull()) {
            Image tempA = sourceA;
            if (tempA.width() != w || tempA.height() != h) {
                tempA = tempA.resized(w, h);
            }
            target.compositeOver(tempA, 255, offsetX_A, offsetY_A);
        }
    }

    // For Image B
    if (offsetX_B > -w && offsetX_B < w && offsetY_B > -h && offsetY_B < h) {
        if (!sourceB.isNull()) {
            Image tempB = sourceB;
            if (tempB.width() != w || tempB.height() != h) {
                tempB = tempB.resized(w, h);
            }
            target.compositeOver(tempB, 255, offsetX_B, offsetY_B);
        }
    }
}

} // namespace Img2Gif
