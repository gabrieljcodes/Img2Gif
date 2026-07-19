#pragma once

#include "core/Image.h"
#include "core/ProjectModel.h"
#include "core/Timeline.h"

#include <QObject>
#include <memory>
#include <vector>

namespace Img2Gif {

/// The heart of the application: renders any frame of the animation using
/// the configured effects pipeline.  Used identically by both the real-time
/// preview and the export pipeline to guarantee WYSIWYG output.
class AnimationRenderer : public QObject {
    Q_OBJECT

public:
    explicit AnimationRenderer(ProjectModel* model, QObject* parent = nullptr);

    /// Rebuild internal state after settings or images change.
    void rebuild();

    /// Render a single frame at the given index.
    /// Returns a 32-bit RGBA Image at the output resolution.
    Image renderFrame(int frameIndex) const;

    /// Render all frames sequentially.  Emits progress signals.
    std::vector<Image> renderAllFrames();

    /// Total number of frames in the animation.
    int totalFrames() const { return m_timeline.totalFrames(); }

    /// Total duration in seconds.
    float totalDuration() const { return m_timeline.totalDuration(); }

signals:
    void renderProgress(int current, int total);

private:
    /// Load and cache a source image at the given index, resized to output res.
    const Image& cachedImage(int index) const;

    /// Apply the current display effect (zoom, pan, rotation, etc.) to an image.
    Image applyDisplayEffect(const Image& source, float progress) const;

    ProjectModel*              m_model;
    Timeline                   m_timeline;
    mutable std::vector<Image> m_imageCache; // lazily loaded, output-resolution
};

} // namespace Img2Gif
