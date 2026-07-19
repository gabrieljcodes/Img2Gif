#include "AnimationRenderer.h"

#include "effects/CrossfadeEffect.h"
#include "effects/FadeEffect.h"
#include "effects/ZoomEffect.h"
#include "effects/PanEffect.h"
#include "effects/RotationEffect.h"
#include "effects/SlideTransition.h"
#include "effects/ZoomTransition.h"

#include <cstring>

namespace Img2Gif {

AnimationRenderer::AnimationRenderer(ProjectModel* model, QObject* parent)
    : QObject(parent)
    , m_model(model)
{
    rebuild();
}

void AnimationRenderer::rebuild() {
    m_imageCache.clear();
    m_imageCache.resize(m_model->imagePaths().size());
    m_timeline.rebuild(*m_model);
}

// ─────────────────────────────────────────────────────────────────────────────
// Image cache
// ─────────────────────────────────────────────────────────────────────────────

const Image& AnimationRenderer::cachedImage(int index) const {
    const auto& paths = m_model->imagePaths();
    if (index < 0 || index >= paths.size()) {
        static Image empty;
        return empty;
    }

    // Grow cache vector if needed
    if (m_imageCache.size() <= static_cast<size_t>(index)) {
        m_imageCache.resize(index + 1);
    }

    if (m_imageCache[index].isNull()) {
        Image raw = Image::fromFile(paths[index]);
        if (!raw.isNull()) {
            m_imageCache[index] = raw.resized(m_model->outputWidth(),
                                              m_model->outputHeight(),
                                              m_model->scaleMode());
        }
    }

    return m_imageCache[index];
}

// ─────────────────────────────────────────────────────────────────────────────
// Display effects (applied during the static display phase of each image)
// ─────────────────────────────────────────────────────────────────────────────

Image AnimationRenderer::applyDisplayEffect(const Image& source, float progress) const {
    const int w = m_model->outputWidth();
    const int h = m_model->outputHeight();
    Image target(w, h);

    TransitionType type = m_model->transitionType();
    EasingType easing   = m_model->easingType();

    // Some transition types also serve as per-image display effects
    switch (type) {
    case TransitionType::Rotation: {
        RotationEffect fx(0.0f, 10.0f);
        fx.apply(target, source, progress, easing);
        return target;
    }
    default:
        // No display-phase effect: just copy the source
        if (source.width() == w && source.height() == h) {
            std::memcpy(target.data(), source.data(), target.byteCount());
        } else {
            target = source.resized(w, h);
        }
        return target;
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Frame rendering
// ─────────────────────────────────────────────────────────────────────────────

Image AnimationRenderer::renderFrame(int frameIndex) const {
    const int w = m_model->outputWidth();
    const int h = m_model->outputHeight();
    Image result(w, h);
    result.fill(0, 0, 0, 255); // black background

    FrameInfo fi = m_timeline.frameInfo(frameIndex);

    if (fi.imageIndexA < 0) return result;

    const Image& imgA = cachedImage(fi.imageIndexA);
    if (imgA.isNull()) return result;

    if (!fi.inTransition) {
        // Pure display phase — apply display effect
        result = applyDisplayEffect(imgA, fi.progressA);
    } else {
        // Transition phase — blend between A and B
        TransitionType type = m_model->transitionType();
        EasingType easing   = m_model->easingType();

        if (fi.imageIndexB < 0) {
            // No B image (shouldn't happen if timeline is correct)
            result = applyDisplayEffect(imgA, 1.0f);
        } else {
            const Image& imgB = cachedImage(fi.imageIndexB);

            if (imgB.isNull()) {
                // If the next image failed to load, skip transition and stay on imgA
                result = applyDisplayEffect(imgA, 1.0f);
            } else {
                switch (type) {
                case TransitionType::Crossfade:
                case TransitionType::Rotation: {
                    // Crossfade between the two images (with their display effects applied dynamically)
                    Image frameA = applyDisplayEffect(imgA, fi.progressA);
                    Image frameB = applyDisplayEffect(imgB, fi.progressB);
                    CrossfadeEffect crossfade;
                    crossfade.apply(result, frameA, frameB, fi.transitionT, easing);
                    break;
                }

                case TransitionType::ZoomIn: {
                    Image frameA = applyDisplayEffect(imgA, fi.progressA);
                    Image frameB = applyDisplayEffect(imgB, fi.progressB);
                    ZoomTransition fx(ZoomTransition::Direction::In);
                    fx.apply(result, frameA, frameB, fi.transitionT, easing);
                    break;
                }

                case TransitionType::ZoomOut: {
                    Image frameA = applyDisplayEffect(imgA, fi.progressA);
                    Image frameB = applyDisplayEffect(imgB, fi.progressB);
                    ZoomTransition fx(ZoomTransition::Direction::Out);
                    fx.apply(result, frameA, frameB, fi.transitionT, easing);
                    break;
                }

                case TransitionType::PanLeft: {
                    Image frameA = applyDisplayEffect(imgA, fi.progressA);
                    Image frameB = applyDisplayEffect(imgB, fi.progressB);
                    SlideTransition fx(SlideTransition::Direction::Left);
                    fx.apply(result, frameA, frameB, fi.transitionT, easing);
                    break;
                }

                case TransitionType::PanRight: {
                    Image frameA = applyDisplayEffect(imgA, fi.progressA);
                    Image frameB = applyDisplayEffect(imgB, fi.progressB);
                    SlideTransition fx(SlideTransition::Direction::Right);
                    fx.apply(result, frameA, frameB, fi.transitionT, easing);
                    break;
                }

                case TransitionType::PanUp: {
                    Image frameA = applyDisplayEffect(imgA, fi.progressA);
                    Image frameB = applyDisplayEffect(imgB, fi.progressB);
                    SlideTransition fx(SlideTransition::Direction::Up);
                    fx.apply(result, frameA, frameB, fi.transitionT, easing);
                    break;
                }

                case TransitionType::PanDown: {
                    Image frameA = applyDisplayEffect(imgA, fi.progressA);
                    Image frameB = applyDisplayEffect(imgB, fi.progressB);
                    SlideTransition fx(SlideTransition::Direction::Down);
                    fx.apply(result, frameA, frameB, fi.transitionT, easing);
                    break;
                }

            case TransitionType::FadeIn: {
                // A fades out, B fades in
                Image frameA = applyDisplayEffect(imgA, fi.progressA);
                Image outA(w, h);
                outA.fill(0, 0, 0, 255);
                FadeOutEffect fadeOut;
                fadeOut.apply(outA, frameA, fi.transitionT, easing);

                Image frameB = applyDisplayEffect(imgB, fi.progressB);
                Image outB(w, h);
                outB.fill(0, 0, 0, 255);
                FadeInEffect fadeIn;
                fadeIn.apply(outB, frameB, fi.transitionT, easing);

                // Composite B over A
                result = outA;
                result.compositeOver(outB, 255);
                break;
            }

            case TransitionType::FadeOut: {
                // Same as FadeIn but reversed visually
                Image frameA = applyDisplayEffect(imgA, fi.progressA);
                Image outA(w, h);
                outA.fill(0, 0, 0, 255);
                FadeOutEffect fadeOut;
                fadeOut.apply(outA, frameA, fi.transitionT, easing);

                Image frameB = applyDisplayEffect(imgB, fi.progressB);
                Image outB(w, h);
                outB.fill(0, 0, 0, 255);
                FadeInEffect fadeIn;
                fadeIn.apply(outB, frameB, fi.transitionT, easing);

                result = outA;
                result.compositeOver(outB, 255);
                break;
            }

            case TransitionType::None:
            default:
                // Hard cut at t >= 0.5
                if (fi.transitionT < 0.5f) {
                    std::memcpy(result.data(), imgA.data(), result.byteCount());
                } else {
                    if (!imgB.isNull()) {
                        std::memcpy(result.data(), imgB.data(), result.byteCount());
                    }
                }
                break;
            }
            }
        }
    }

    return result;
}

std::vector<Image> AnimationRenderer::renderAllFrames() {
    const int total = m_timeline.totalFrames();
    std::vector<Image> frames;
    frames.reserve(total);

    for (int i = 0; i < total; ++i) {
        frames.push_back(renderFrame(i));
        emit renderProgress(i + 1, total);
    }

    return frames;
}

} // namespace Img2Gif
