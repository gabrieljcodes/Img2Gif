#pragma once

#include "core/Image.h"
#include "core/Easing.h"

namespace Img2Gif {

/// Abstract base class for all animation effects.
///
/// An effect takes a source image and a normalised time value t ∈ [0, 1],
/// applies a visual transformation, and writes the result into the target
/// buffer.  The easing function is applied to `t` *before* the effect uses it.
class Effect {
public:
    virtual ~Effect() = default;

    /// Apply the effect.
    /// @param target    Output image (must already be allocated to correct size).
    /// @param source    Input image.
    /// @param t         Normalised progress [0, 1].
    /// @param easing    Which easing curve to apply to `t`.
    virtual void apply(Image& target, const Image& source,
                       float t, EasingType easing) const = 0;
};

/// An effect that blends between two images (e.g. crossfade).
class TransitionEffect {
public:
    virtual ~TransitionEffect() = default;

    /// Apply the transition between two images.
    /// @param target    Output image.
    /// @param from      Outgoing image.
    /// @param to        Incoming image.
    /// @param t         Normalised transition progress [0, 1].
    /// @param easing    Easing curve.
    virtual void apply(Image& target, const Image& from, const Image& to,
                       float t, EasingType easing) const = 0;
};

} // namespace Img2Gif
