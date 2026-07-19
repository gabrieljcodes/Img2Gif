#pragma once

#include <cmath>
#include <algorithm>

namespace Img2Gif {

/// Available easing function types.
enum class EasingType {
    Linear,
    EaseIn,        // Quadratic
    EaseOut,       // Quadratic
    EaseInOut,     // Quadratic
    EaseInCubic,
    EaseOutCubic,
    EaseInOutCubic,
};

/// Apply the chosen easing function to a normalised time value t ∈ [0, 1].
/// The return value is also in [0, 1] (clamped).
inline float applyEasing(float t, EasingType type) {
    t = std::clamp(t, 0.0f, 1.0f);

    switch (type) {
    case EasingType::Linear:
        return t;

    case EasingType::EaseIn:
        return t * t;

    case EasingType::EaseOut:
        return t * (2.0f - t);

    case EasingType::EaseInOut:
        return t < 0.5f
            ? 2.0f * t * t
            : 1.0f - std::pow(-2.0f * t + 2.0f, 2.0f) / 2.0f;

    case EasingType::EaseInCubic:
        return t * t * t;

    case EasingType::EaseOutCubic: {
        float u = 1.0f - t;
        return 1.0f - u * u * u;
    }

    case EasingType::EaseInOutCubic:
        return t < 0.5f
            ? 4.0f * t * t * t
            : 1.0f - std::pow(-2.0f * t + 2.0f, 3.0f) / 2.0f;

    default:
        return t;
    }
}

} // namespace Img2Gif
