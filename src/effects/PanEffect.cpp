#include "PanEffect.h"

#include <cstring>
#include <algorithm>

namespace Img2Gif {

PanEffect::PanEffect(Direction dir)
    : m_direction(dir)
{}

void PanEffect::apply(Image& target, const Image& source,
                      float t, EasingType easing) const {
    float et = applyEasing(t, easing);

    // We zoom in slightly (1.15x) so there's room to pan without showing edges.
    const float zoomScale = 1.0f + m_panAmount;
    float viewW = source.width()  / zoomScale;
    float viewH = source.height() / zoomScale;

    // Compute pan offset based on direction
    float maxPanX = source.width()  - viewW;
    float maxPanY = source.height() - viewH;

    float offsetX = maxPanX / 2.0f; // default centred
    float offsetY = maxPanY / 2.0f;

    switch (m_direction) {
    case Direction::Left:
        offsetX = maxPanX * (1.0f - et);
        break;
    case Direction::Right:
        offsetX = maxPanX * et;
        break;
    case Direction::Up:
        offsetY = maxPanY * (1.0f - et);
        break;
    case Direction::Down:
        offsetY = maxPanY * et;
        break;
    }

    Image panned = source.sampleRegion(offsetX, offsetY, viewW, viewH,
                                       target.width(), target.height());

    if (panned.width() == target.width() && panned.height() == target.height()) {
        std::memcpy(target.data(), panned.data(), target.byteCount());
    }
}

} // namespace Img2Gif
