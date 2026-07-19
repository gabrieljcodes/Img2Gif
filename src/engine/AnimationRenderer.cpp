#include "AnimationRenderer.h"

#include "effects/CrossfadeEffect.h"
#include "effects/FadeEffect.h"
#include "effects/ZoomEffect.h"
#include "effects/PanEffect.h"
#include "effects/RotationEffect.h"
#include "effects/SlideTransition.h"
#include "effects/ZoomTransition.h"

#include <cstring>
#include <QDebug>
#include <QThread>

namespace Img2Gif {

static const char* vertexShaderSource = R"(
#version 330 core
out vec2 v_texCoord;
void main() {
    vec2 pos = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
    gl_Position = vec4(pos * 2.0 - 1.0, 0.0, 1.0);
    v_texCoord = vec2(pos.x, 1.0 - pos.y);
}
)";

static const char* fragmentShaderSource = R"(
#version 330 core
in vec2 v_texCoord;
out vec4 fragColor;

uniform sampler2D texA;
uniform sampler2D texB;
uniform float progress;
uniform int transitionType;

// Pre-multiplied alpha blend for QImage formats
vec4 blendOver(vec4 top, vec4 bottom) {
    float alpha = top.a + bottom.a * (1.0 - top.a);
    if (alpha == 0.0) return vec4(0.0);
    vec3 color = (top.rgb * top.a + bottom.rgb * bottom.a * (1.0 - top.a)) / alpha;
    return vec4(color, alpha);
}

vec4 sampleA(vec2 uv) {
    if (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0) return vec4(0.0);
    return texture(texA, uv);
}

vec4 sampleB(vec2 uv) {
    if (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0) return vec4(0.0);
    return texture(texB, uv);
}

void main() {
    vec2 uv = v_texCoord;

    vec4 colorA = sampleA(uv);
    vec4 colorB = sampleB(uv);

    if (transitionType == 0) { // None
        fragColor = progress < 0.5 ? colorA : colorB;
    } 
    else if (transitionType == 1) { // FadeIn
        vec4 fadedB = colorB * progress;
        fragColor = blendOver(fadedB, colorA);
    }
    else if (transitionType == 2) { // FadeOut
        vec4 fadedA = colorA * (1.0 - progress);
        fragColor = blendOver(colorB, fadedA);
    }
    else if (transitionType == 3 || transitionType == 10) { // Crossfade & Rotation
        fragColor = mix(colorA, colorB, progress);
    }
    else if (transitionType == 4) { // ZoomIn
        float scale = progress;
        if (scale > 0.01) {
            vec2 centerUV = (uv - 0.5) / scale + 0.5;
            vec4 b = sampleB(centerUV) * progress;
            fragColor = blendOver(b, colorA);
        } else {
            fragColor = colorA;
        }
    }
    else if (transitionType == 5) { // ZoomOut
        float scale = 1.0 - progress;
        if (scale > 0.01) {
            vec2 centerUV = (uv - 0.5) / scale + 0.5;
            vec4 a = sampleA(centerUV) * scale;
            fragColor = blendOver(a, colorB);
        } else {
            fragColor = colorB;
        }
    }
    else if (transitionType == 6) { // PanLeft
        vec4 a = sampleA(vec2(uv.x + progress, uv.y));
        vec4 b = sampleB(vec2(uv.x - (1.0 - progress), uv.y));
        fragColor = blendOver(b, a);
    }
    else if (transitionType == 7) { // PanRight
        vec4 a = sampleA(vec2(uv.x - progress, uv.y));
        vec4 b = sampleB(vec2(uv.x + (1.0 - progress), uv.y));
        fragColor = blendOver(b, a);
    }
    else if (transitionType == 8) { // PanUp
        vec4 a = sampleA(vec2(uv.x, uv.y - progress)); // Flipped Y for texture coordinates
        vec4 b = sampleB(vec2(uv.x, uv.y + (1.0 - progress)));
        fragColor = blendOver(b, a);
    }
    else if (transitionType == 9) { // PanDown
        vec4 a = sampleA(vec2(uv.x, uv.y + progress));
        vec4 b = sampleB(vec2(uv.x, uv.y - (1.0 - progress)));
        fragColor = blendOver(b, a);
    }
}
)";

AnimationRenderer::AnimationRenderer(ProjectModel* model, QObject* parent)
    : QObject(parent)
    , m_model(model)
{
    m_hardwareAccelerated = initGL();
    if (!m_hardwareAccelerated) {
        qWarning() << "GPU acceleration failed to initialize. Falling back to CPU rendering.";
    } else {
        qInfo() << "GPU acceleration enabled!";
    }
    
    rebuild();
}

AnimationRenderer::~AnimationRenderer() {
    if (m_hardwareAccelerated && m_glContext) {
        m_glContext->makeCurrent(m_surface.get());
        m_cache.clear();
        m_fbo.reset();
        m_shader.reset();
        m_glContext->doneCurrent();
    }
}

bool AnimationRenderer::initGL() {
    m_glContext = std::make_unique<QOpenGLContext>();
    m_glContext->setFormat(QSurfaceFormat::defaultFormat());
    if (!m_glContext->create()) return false;

    m_surface = std::make_unique<QOffscreenSurface>();
    m_surface->setFormat(m_glContext->format());
    m_surface->create();

    if (!m_glContext->makeCurrent(m_surface.get())) return false;
    
    initializeOpenGLFunctions();

    m_shader = std::make_unique<QOpenGLShaderProgram>();
    if (!m_shader->addShaderFromSourceCode(QOpenGLShader::Vertex, vertexShaderSource)) return false;
    if (!m_shader->addShaderFromSourceCode(QOpenGLShader::Fragment, fragmentShaderSource)) return false;
    if (!m_shader->link()) return false;

    m_glContext->doneCurrent();
    return true;
}

void AnimationRenderer::rebuild() {
    if (m_hardwareAccelerated) {
        m_glContext->makeCurrent(m_surface.get());
    }
    
    m_cache.clear();
    m_cache.resize(m_model->imagePaths().size());
    
    if (m_hardwareAccelerated) {
        QOpenGLFramebufferObjectFormat fboFormat;
        fboFormat.setAttachment(QOpenGLFramebufferObject::NoAttachment);
        m_fbo = std::make_unique<QOpenGLFramebufferObject>(
            m_model->outputWidth(), m_model->outputHeight(), fboFormat);
            
        m_glContext->doneCurrent();
    }
    
    m_timeline.rebuild(*m_model);
}

void AnimationRenderer::ensureCached(int index) {
    const auto& paths = m_model->imagePaths();
    if (index < 0 || index >= paths.size()) return;

    if (m_cache.size() <= static_cast<size_t>(index)) {
        m_cache.resize(index + 1);
    }

    if (!m_cache[index]) {
        m_cache[index] = std::make_unique<CacheEntry>();
        Image raw = Image::fromFile(paths[index]);
        if (!raw.isNull()) {
            m_cache[index]->cpuImage = raw.resized(m_model->outputWidth(),
                                                   m_model->outputHeight(),
                                                   m_model->scaleMode());
            
            if (m_hardwareAccelerated) {
                m_glContext->makeCurrent(m_surface.get());
                m_cache[index]->glTexture = std::make_unique<QOpenGLTexture>(
                    m_cache[index]->cpuImage.toQImage().convertToFormat(QImage::Format_RGBA8888));
                m_cache[index]->glTexture->setMinificationFilter(QOpenGLTexture::Linear);
                m_cache[index]->glTexture->setMagnificationFilter(QOpenGLTexture::Linear);
                m_cache[index]->glTexture->setWrapMode(QOpenGLTexture::ClampToEdge);
                m_glContext->doneCurrent();
            }
        }
    }
}

Image AnimationRenderer::renderFrame(int frameIndex) {
    if (m_hardwareAccelerated) {
        QImage qimg = renderFrameQImage(frameIndex);
        return Image::fromRGBA(qimg.constBits(), qimg.width(), qimg.height());
    } else {
        return renderFrameCPU(frameIndex);
    }
}

QImage AnimationRenderer::renderFrameQImage(int frameIndex) {
    if (!m_hardwareAccelerated) {
        return renderFrameCPU(frameIndex).toQImage().copy();
    }

    FrameInfo fi = m_timeline.frameInfo(frameIndex);
    if (fi.imageIndexA < 0) {
        QImage empty(m_model->outputWidth(), m_model->outputHeight(), QImage::Format_RGBA8888);
        empty.fill(Qt::black);
        return empty;
    }

    ensureCached(fi.imageIndexA);
    if (fi.inTransition && fi.imageIndexB >= 0) ensureCached(fi.imageIndexB);

    m_glContext->makeCurrent(m_surface.get());

    m_fbo->bind();
    glViewport(0, 0, m_model->outputWidth(), m_model->outputHeight());
    
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);

    m_shader->bind();

    // Bind Texture A
    if (m_cache[fi.imageIndexA] && m_cache[fi.imageIndexA]->glTexture) {
        m_cache[fi.imageIndexA]->glTexture->bind(0);
    }
    m_shader->setUniformValue("texA", 0);

    // Bind Texture B
    if (fi.inTransition && fi.imageIndexB >= 0 && m_cache[fi.imageIndexB] && m_cache[fi.imageIndexB]->glTexture) {
        m_cache[fi.imageIndexB]->glTexture->bind(1);
    }
    m_shader->setUniformValue("texB", 1);

    m_shader->setUniformValue("progress", fi.inTransition ? fi.transitionT : 0.0f);
    m_shader->setUniformValue("transitionType", static_cast<int>(m_model->transitionType()));

    // Draw fullscreen quad using the hardcoded vertex shader array
    glDrawArrays(GL_TRIANGLES, 0, 3);

    m_shader->release();
    if (fi.inTransition && fi.imageIndexB >= 0 && m_cache[fi.imageIndexB] && m_cache[fi.imageIndexB]->glTexture) {
        m_cache[fi.imageIndexB]->glTexture->release(1);
    }
    if (m_cache[fi.imageIndexA] && m_cache[fi.imageIndexA]->glTexture) {
        m_cache[fi.imageIndexA]->glTexture->release(0);
    }

    m_fbo->release();
    
    QImage resultQImg = m_fbo->toImage().convertToFormat(QImage::Format_RGBA8888);
    m_glContext->doneCurrent();

    return resultQImg;
}

Image AnimationRenderer::applyDisplayEffectCPU(const Image& source, float progress) const {
    const int w = m_model->outputWidth();
    const int h = m_model->outputHeight();
    Image target(w, h);

    TransitionType type = m_model->transitionType();
    EasingType easing   = m_model->easingType();

    if (type == TransitionType::Rotation) {
        RotationEffect fx(0.0f, 10.0f);
        fx.apply(target, source, progress, easing);
        return target;
    }

    if (source.width() == w && source.height() == h) {
        std::memcpy(target.data(), source.data(), target.byteCount());
    } else {
        target = source.resized(w, h);
    }
    return target;
}

Image AnimationRenderer::renderFrameCPU(int frameIndex) const {
    const int w = m_model->outputWidth();
    const int h = m_model->outputHeight();
    Image result(w, h);
    result.fill(0, 0, 0, 255); // black background

    FrameInfo fi = m_timeline.frameInfo(frameIndex);
    if (fi.imageIndexA < 0) return result;

    const_cast<AnimationRenderer*>(this)->ensureCached(fi.imageIndexA);
    const Image& imgA = m_cache[fi.imageIndexA]->cpuImage;
    if (imgA.isNull()) return result;

    if (!fi.inTransition) {
        result = applyDisplayEffectCPU(imgA, fi.progressA);
    } else {
        TransitionType type = m_model->transitionType();
        EasingType easing   = m_model->easingType();

        if (fi.imageIndexB < 0) {
            result = applyDisplayEffectCPU(imgA, 1.0f);
        } else {
            const_cast<AnimationRenderer*>(this)->ensureCached(fi.imageIndexB);
            const Image& imgB = m_cache[fi.imageIndexB]->cpuImage;

            if (imgB.isNull()) {
                result = applyDisplayEffectCPU(imgA, 1.0f);
            } else {
                switch (type) {
                case TransitionType::Crossfade:
                case TransitionType::Rotation: {
                    Image frameA = applyDisplayEffectCPU(imgA, fi.progressA);
                    Image frameB = applyDisplayEffectCPU(imgB, fi.progressB);
                    CrossfadeEffect crossfade;
                    crossfade.apply(result, frameA, frameB, fi.transitionT, easing);
                    break;
                }

                case TransitionType::ZoomIn: {
                    Image frameA = applyDisplayEffectCPU(imgA, fi.progressA);
                    Image frameB = applyDisplayEffectCPU(imgB, fi.progressB);
                    ZoomTransition fx(ZoomTransition::Direction::In);
                    fx.apply(result, frameA, frameB, fi.transitionT, easing);
                    break;
                }

                case TransitionType::ZoomOut: {
                    Image frameA = applyDisplayEffectCPU(imgA, fi.progressA);
                    Image frameB = applyDisplayEffectCPU(imgB, fi.progressB);
                    ZoomTransition fx(ZoomTransition::Direction::Out);
                    fx.apply(result, frameA, frameB, fi.transitionT, easing);
                    break;
                }

                case TransitionType::PanLeft: {
                    Image frameA = applyDisplayEffectCPU(imgA, fi.progressA);
                    Image frameB = applyDisplayEffectCPU(imgB, fi.progressB);
                    SlideTransition fx(SlideTransition::Direction::Left);
                    fx.apply(result, frameA, frameB, fi.transitionT, easing);
                    break;
                }

                case TransitionType::PanRight: {
                    Image frameA = applyDisplayEffectCPU(imgA, fi.progressA);
                    Image frameB = applyDisplayEffectCPU(imgB, fi.progressB);
                    SlideTransition fx(SlideTransition::Direction::Right);
                    fx.apply(result, frameA, frameB, fi.transitionT, easing);
                    break;
                }

                case TransitionType::PanUp: {
                    Image frameA = applyDisplayEffectCPU(imgA, fi.progressA);
                    Image frameB = applyDisplayEffectCPU(imgB, fi.progressB);
                    SlideTransition fx(SlideTransition::Direction::Up);
                    fx.apply(result, frameA, frameB, fi.transitionT, easing);
                    break;
                }

                case TransitionType::PanDown: {
                    Image frameA = applyDisplayEffectCPU(imgA, fi.progressA);
                    Image frameB = applyDisplayEffectCPU(imgB, fi.progressB);
                    SlideTransition fx(SlideTransition::Direction::Down);
                    fx.apply(result, frameA, frameB, fi.transitionT, easing);
                    break;
                }

                case TransitionType::FadeIn: {
                    Image frameA = applyDisplayEffectCPU(imgA, fi.progressA);
                    Image outA(w, h);
                    outA.fill(0, 0, 0, 255);
                    FadeOutEffect fadeOut;
                    fadeOut.apply(outA, frameA, fi.transitionT, easing);

                    Image frameB = applyDisplayEffectCPU(imgB, fi.progressB);
                    Image outB(w, h);
                    outB.fill(0, 0, 0, 255);
                    FadeInEffect fadeIn;
                    fadeIn.apply(outB, frameB, fi.transitionT, easing);

                    result = outA;
                    result.compositeOver(outB, 255);
                    break;
                }

                case TransitionType::FadeOut: {
                    Image frameA = applyDisplayEffectCPU(imgA, fi.progressA);
                    Image outA(w, h);
                    outA.fill(0, 0, 0, 255);
                    FadeOutEffect fadeOut;
                    fadeOut.apply(outA, frameA, fi.transitionT, easing);

                    Image frameB = applyDisplayEffectCPU(imgB, fi.progressB);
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
