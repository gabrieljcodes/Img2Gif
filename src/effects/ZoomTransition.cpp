#include "ZoomTransition.h"
#include <algorithm>
#include <cmath>

namespace Img2Gif {

ZoomTransition::ZoomTransition(Direction dir)
    : m_direction(dir)
{}

void ZoomTransition::apply(Image& target, const Image& sourceA, const Image& sourceB,
                           float t, EasingType easing) const {
    float et = applyEasing(t, easing);

    int w = target.width();
    int h = target.height();

    // Ensure target is fully black transparent or start by drawing bottom layer
    target.fill(0, 0, 0, 255);

    if (m_direction == Direction::In) {
        // Zoom In: Image A is static in background, Image B zooms in from center
        if (!sourceA.isNull()) {
            Image tempA = sourceA;
            if (tempA.width() != w || tempA.height() != h) {
                tempA = tempA.resized(w, h);
            }
            target.compositeOver(tempA, 255, 0, 0);
        }

        if (!sourceB.isNull() && et > 0.01f) {
            float scale = et;
            int newW = std::max(1, static_cast<int>(w * scale));
            int newH = std::max(1, static_cast<int>(h * scale));

            Image tempB = sourceB;
            if (tempB.width() != w || tempB.height() != h) {
                tempB = tempB.resized(w, h);
            }
            Image scaledB = tempB.resized(newW, newH);

            int offsetX = (w - newW) / 2;
            int offsetY = (h - newH) / 2;
            target.compositeOver(scaledB, static_cast<uint8_t>(255 * et), offsetX, offsetY);
        }
    } else {
        // Zoom Out: Image B is static in background, Image A zooms out into center
        if (!sourceB.isNull()) {
            Image tempB = sourceB;
            if (tempB.width() != w || tempB.height() != h) {
                tempB = tempB.resized(w, h);
            }
            target.compositeOver(tempB, 255, 0, 0);
        }

        if (!sourceA.isNull() && et < 0.99f) {
            float scale = 1.0f - et;
            int newW = std::max(1, static_cast<int>(w * scale));
            int newH = std::max(1, static_cast<int>(h * scale));

            Image tempA = sourceA;
            if (tempA.width() != w || tempA.height() != h) {
                tempA = tempA.resized(w, h);
            }
            Image scaledA = tempA.resized(newW, newH);

            int offsetX = (w - newW) / 2;
            int offsetY = (h - newH) / 2;
            target.compositeOver(scaledA, static_cast<uint8_t>(255 * (1.0f - et)), offsetX, offsetY);
        }
    }
}

} // namespace Img2Gif
