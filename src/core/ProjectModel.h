#pragma once

#include "Easing.h"
#include "Image.h"

#include <QObject>
#include <QString>
#include <QStringList>

namespace Img2Gif {

/// Supported output animation formats.
enum class OutputFormat {
    GIF,
    WebP,
    APNG,
};

/// Transition effect applied between consecutive images.
enum class TransitionType {
    None,
    FadeIn,
    FadeOut,
    Crossfade,
    ZoomIn,        // Ken Burns: zoom in
    ZoomOut,       // Ken Burns: zoom out
    PanLeft,
    PanRight,
    PanUp,
    PanDown,
    Rotation,
};

struct TimelineItem {
    QString originalPath;
    bool isAnimation;
    QStringList extractedFramePaths; // Cached frames for playback/export
    int loopCount = 1;               // Number of times to loop this animation
};

/// Central data model that holds all project state.
/// Emits signals when data changes so the UI can react.
class ProjectModel : public QObject {
    Q_OBJECT

public:
    explicit ProjectModel(QObject* parent = nullptr);
    ~ProjectModel();

    // ── Image list ─────────────────────────────────────────────────────

    /// Load all supported images from a directory.  Sorts by filename.
    void loadFolder(const QString& folderPath);

    /// Add individual files to the project.
    void addFiles(const QStringList& filePaths);

    /// Clear all images from the project.
    void clearAll();

    /// Check if a file is a supported image type.
    static bool isSupportedImage(const QString& path);

    const QList<TimelineItem>& items() const { return m_items; }
    int itemCount() const { return m_items.size(); }
    QStringList flatImagePaths() const; // Returns all frames flattened

    /// Move an image from index `from` to index `to`.
    void moveImage(int from, int to);

    /// Remove the image at the given index.
    void removeImage(int index);

    /// Set how many times an animation item should loop.
    void setItemLoopCount(int index, int loops);

    // ── Animation settings ─────────────────────────────────────────────

    int   fps()                const { return m_fps; }
    float durationPerImage()   const { return m_durationPerImage; }
    float transitionDuration() const { return m_transitionDuration; }
    int   outputWidth()        const { return m_outputWidth; }
    int   outputHeight()       const { return m_outputHeight; }
    bool  lockAspectRatio()    const { return m_lockAspectRatio; }
    OutputFormat  outputFormat()     const { return m_outputFormat; }
    TransitionType transitionType()  const { return m_transitionType; }
    EasingType     easingType()      const { return m_easingType; }
    bool  loop()               const { return m_loop; }
    int   gifQuality()         const { return m_gifQuality; }

    int   webpQuality()        const { return m_webpQuality; }
    void setWebpQuality(int v);
    ImageScaleMode scaleMode() const { return m_scaleMode; }

    void setFps(int v);
    void setDurationPerImage(float v);
    void setTransitionDuration(float v);
    void setOutputWidth(int v);
    void setOutputHeight(int v);
    void setLockAspectRatio(bool v);
    void setOutputFormat(OutputFormat v);
    void setTransitionType(TransitionType v);
    void setEasingType(EasingType v);
    void setLoop(bool v);
    void setGifQuality(int v);
    void setScaleMode(ImageScaleMode v);

    void importSettings(const QString& path);
    void exportSettings(const QString& path);

signals:
    void imagesChanged();
    void settingsChanged();
    void extractProgress(int current, int total); // For UI progress bar

private:
    void loadSettings();
    void saveSettings();

    QList<TimelineItem> m_items;
    QString m_sessionTempDir;

    int            m_fps                = 15;
    float          m_durationPerImage   = 2.0f;   // seconds
    float          m_transitionDuration = 0.5f;   // seconds
    int            m_outputWidth        = 410;
    int            m_outputHeight       = 640;
    bool           m_lockAspectRatio    = true;
    OutputFormat   m_outputFormat       = OutputFormat::GIF;
    TransitionType m_transitionType     = TransitionType::Crossfade;
    EasingType     m_easingType         = EasingType::EaseInOut;
    bool           m_loop              = true;
    int            m_gifQuality        = 80;       // 0–100
    int            m_webpQuality       = 80;       // 0–100
    ImageScaleMode m_scaleMode         = ImageScaleMode::Crop;
};

} // namespace Img2Gif
