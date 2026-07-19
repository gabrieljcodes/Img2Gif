#pragma once

#include "core/Image.h"
#include "core/ProjectModel.h"
#include "core/Timeline.h"

#include <QObject>
#include <QOpenGLFunctions>
#include <QOpenGLContext>
#include <QOffscreenSurface>
#include <QOpenGLFramebufferObject>
#include <QOpenGLShaderProgram>
#include <QOpenGLTexture>
#include <memory>
#include <vector>

namespace Img2Gif {

/// The heart of the application: renders any frame of the animation using
/// the configured effects pipeline.  Used identically by both the real-time
/// preview and the export pipeline to guarantee WYSIWYG output.
class AnimationRenderer : public QObject, protected QOpenGLFunctions {
    Q_OBJECT

public:
    explicit AnimationRenderer(ProjectModel* model, QObject* parent = nullptr);
    ~AnimationRenderer() override;

    /// Rebuild internal state after settings or images change.
    void rebuild();

    /// Render a single frame at the given index.
    /// Returns a 32-bit RGBA Image at the output resolution.
    Image renderFrame(int frameIndex);

    /// Renders and returns a QImage directly to avoid CPU memory copies during preview
    QImage renderFrameQImage(int frameIndex);

    /// Render all frames sequentially.  Emits progress signals.
    std::vector<Image> renderAllFrames();

    /// Total number of frames in the animation.
    int totalFrames() const { return m_timeline.totalFrames(); }

    /// Total duration in seconds.
    float totalDuration() const { return m_timeline.totalDuration(); }

signals:
    void renderProgress(int current, int total);

private:
    /// CPU Fallback paths
    Image renderFrameCPU(int frameIndex) const;
    Image applyDisplayEffectCPU(const Image& source, float progress) const;

    /// GPU Rendering paths
    bool initGL();

    /// Load and cache a source image at the given path
    void ensureCached(const QString& path);

    ProjectModel* m_model;
    Timeline      m_timeline;

    bool m_hardwareAccelerated = false;

    // GPU resources
    std::unique_ptr<QOpenGLContext>           m_glContext;
    std::unique_ptr<QOffscreenSurface>        m_surface;
    std::unique_ptr<QOpenGLFramebufferObject> m_fbo;
    std::unique_ptr<QOpenGLShaderProgram>     m_shader;

    struct CacheEntry {
        Image cpuImage;
        std::unique_ptr<QOpenGLTexture> glTexture;
    };
    QHash<QString, std::shared_ptr<CacheEntry>> m_cache;
};

} // namespace Img2Gif
