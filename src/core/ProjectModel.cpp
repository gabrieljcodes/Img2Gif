#include "ProjectModel.h"

#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <algorithm>

#include "MediaExtractor.h"
#include <QCoreApplication>
#include <QGuiApplication>

namespace Img2Gif {

ProjectModel::ProjectModel(QObject* parent)
    : QObject(parent)
{
    loadSettings();
    m_sessionTempDir = QDir::tempPath() + "/Img2Gif_" + QString::number(QCoreApplication::applicationPid());
}

ProjectModel::~ProjectModel() {
    QDir(m_sessionTempDir).removeRecursively();
}

// ─────────────────────────────────────────────────────────────────────────────
// Image list management
// ─────────────────────────────────────────────────────────────────────────────

bool ProjectModel::isSupportedImage(const QString& path) {
    QFileInfo fi(path);
    QString ext = fi.suffix().toLower();
    return ext == "png" || ext == "jpg" || ext == "jpeg" || ext == "bmp" || ext == "tga" ||
           MediaExtractor::isVideo(path) || MediaExtractor::isGifOrWebp(path);
}

void ProjectModel::addFiles(const QStringList& filePaths) {
    bool added = false;
    for (int i = 0; i < filePaths.size(); ++i) {
        const auto& path = filePaths[i];
        if (isSupportedImage(path)) {
            TimelineItem item;
            item.originalPath = path;
            item.isAnimation = MediaExtractor::isVideo(path) || MediaExtractor::isGifOrWebp(path);
            
            emit extractProgress(i, filePaths.size());
            QCoreApplication::processEvents();

            if (item.isAnimation) {
                static int extractCounter = 0;
                QString subDir = m_sessionTempDir + "/" + QFileInfo(path).baseName() + "_" + QString::number(++extractCounter);
                item.extractedFramePaths = MediaExtractor::extractFrames(path, subDir, m_fps);
            } else {
                item.extractedFramePaths.append(path);
            }

            m_items.append(item);
            added = true;
        }
    }
    
    emit extractProgress(filePaths.size(), filePaths.size()); // hide progress

    if (added) {
        emit imagesChanged();
    }
}

void ProjectModel::clearAll() {
    if (m_items.isEmpty()) return;
    m_items.clear();
    QDir(m_sessionTempDir).removeRecursively(); // cleanup temp files
    emit imagesChanged();
}

void ProjectModel::loadFolder(const QString& folderPath) {
    QDir dir(folderPath);
    if (!dir.exists()) return;

    static const QStringList filters = {
        "*.png", "*.jpg", "*.jpeg", "*.bmp", "*.tga", "*.gif", "*.webp", "*.mp4", "*.avi", "*.mkv", "*.mov", "*.webm"
    };

    QFileInfoList entries = dir.entryInfoList(filters, QDir::Files, QDir::Name);

    QStringList paths;
    for (const auto& fi : entries) {
        paths.append(fi.absoluteFilePath());
    }

    std::sort(paths.begin(), paths.end(),
              [](const QString& a, const QString& b) {
                  return QFileInfo(a).fileName()
                         .compare(QFileInfo(b).fileName(), Qt::CaseInsensitive) < 0;
              });

    addFiles(paths);
}

void ProjectModel::moveImage(int from, int to) {
    if (from < 0 || from >= m_items.size()) return;
    if (to   < 0 || to   >= m_items.size()) return;
    m_items.move(from, to);
    emit imagesChanged();
}

void ProjectModel::removeImage(int index) {
    if (index < 0 || index >= m_items.size()) return;
    m_items.removeAt(index);
    emit imagesChanged();
}

void ProjectModel::setItemLoopCount(int index, int loops) {
    if (index < 0 || index >= m_items.size()) return;
    if (m_items[index].loopCount == loops) return;
    m_items[index].loopCount = std::max(1, loops);
    emit imagesChanged();
}

QStringList ProjectModel::flatImagePaths() const {
    QStringList paths;
    for (const auto& item : m_items) {
        int loops = std::max(1, item.loopCount);
        if (item.extractedFramePaths.isEmpty()) {
            for (int i = 0; i < loops; ++i) {
                paths.append(item.originalPath); // Fallback
            }
        } else {
            for (int i = 0; i < loops; ++i) {
                paths.append(item.extractedFramePaths);
            }
        }
    }
    return paths;
}

// ─────────────────────────────────────────────────────────────────────────────
// Settings mutators
// ─────────────────────────────────────────────────────────────────────────────

void ProjectModel::loadSettings() {
    QSettings settings;
    m_fps = settings.value("fps", m_fps).toInt();
    m_durationPerImage = settings.value("durationPerImage", m_durationPerImage).toFloat();
    m_transitionDuration = settings.value("transitionDuration", m_transitionDuration).toFloat();
    m_outputWidth = settings.value("outputWidth", m_outputWidth).toInt();
    m_outputHeight = settings.value("outputHeight", m_outputHeight).toInt();
    m_lockAspectRatio = settings.value("lockAspectRatio", m_lockAspectRatio).toBool();
    m_outputFormat = static_cast<OutputFormat>(settings.value("outputFormat", static_cast<int>(m_outputFormat)).toInt());
    m_transitionType = static_cast<TransitionType>(settings.value("transitionType", static_cast<int>(m_transitionType)).toInt());
    m_easingType = static_cast<EasingType>(settings.value("easingType", static_cast<int>(m_easingType)).toInt());
    m_loop = settings.value("loop", m_loop).toBool();
    m_gifQuality = settings.value("gifQuality", m_gifQuality).toInt();
    m_webpQuality = settings.value("webpQuality", m_webpQuality).toInt();
    m_scaleMode = static_cast<ImageScaleMode>(settings.value("scaleMode", static_cast<int>(m_scaleMode)).toInt());
}

void ProjectModel::saveSettings() {
    QSettings settings;
    settings.setValue("fps", m_fps);
    settings.setValue("durationPerImage", m_durationPerImage);
    settings.setValue("transitionDuration", m_transitionDuration);
    settings.setValue("outputWidth", m_outputWidth);
    settings.setValue("outputHeight", m_outputHeight);
    settings.setValue("lockAspectRatio", m_lockAspectRatio);
    settings.setValue("outputFormat", static_cast<int>(m_outputFormat));
    settings.setValue("transitionType", static_cast<int>(m_transitionType));
    settings.setValue("easingType", static_cast<int>(m_easingType));
    settings.setValue("loop", m_loop);
    settings.setValue("gifQuality", m_gifQuality);
    settings.setValue("webpQuality", m_webpQuality);
    settings.setValue("scaleMode", static_cast<int>(m_scaleMode));
}

void ProjectModel::importSettings(const QString& path) {
    QSettings settings(path, QSettings::IniFormat);
    m_fps = settings.value("fps", m_fps).toInt();
    m_durationPerImage = settings.value("durationPerImage", m_durationPerImage).toFloat();
    m_transitionDuration = settings.value("transitionDuration", m_transitionDuration).toFloat();
    m_outputWidth = settings.value("outputWidth", m_outputWidth).toInt();
    m_outputHeight = settings.value("outputHeight", m_outputHeight).toInt();
    m_lockAspectRatio = settings.value("lockAspectRatio", m_lockAspectRatio).toBool();
    m_outputFormat = static_cast<OutputFormat>(settings.value("outputFormat", static_cast<int>(m_outputFormat)).toInt());
    m_transitionType = static_cast<TransitionType>(settings.value("transitionType", static_cast<int>(m_transitionType)).toInt());
    m_easingType = static_cast<EasingType>(settings.value("easingType", static_cast<int>(m_easingType)).toInt());
    m_loop = settings.value("loop", m_loop).toBool();
    m_gifQuality = settings.value("gifQuality", m_gifQuality).toInt();
    m_webpQuality = settings.value("webpQuality", m_webpQuality).toInt();
    m_scaleMode = static_cast<ImageScaleMode>(settings.value("scaleMode", static_cast<int>(m_scaleMode)).toInt());
    
    // Save to the global app settings as well
    saveSettings();
    emit settingsChanged();
}

void ProjectModel::exportSettings(const QString& path) {
    QSettings settings(path, QSettings::IniFormat);
    settings.setValue("fps", m_fps);
    settings.setValue("durationPerImage", m_durationPerImage);
    settings.setValue("transitionDuration", m_transitionDuration);
    settings.setValue("outputWidth", m_outputWidth);
    settings.setValue("outputHeight", m_outputHeight);
    settings.setValue("lockAspectRatio", m_lockAspectRatio);
    settings.setValue("outputFormat", static_cast<int>(m_outputFormat));
    settings.setValue("transitionType", static_cast<int>(m_transitionType));
    settings.setValue("easingType", static_cast<int>(m_easingType));
    settings.setValue("loop", m_loop);
    settings.setValue("gifQuality", m_gifQuality);
    settings.setValue("webpQuality", m_webpQuality);
    settings.setValue("scaleMode", static_cast<int>(m_scaleMode));
}


void ProjectModel::setFps(int v) {
    if (v == m_fps) return;
    m_fps = std::clamp(v, 1, 60);
    saveSettings();
    emit settingsChanged();
}

void ProjectModel::setDurationPerImage(float v) {
    if (v == m_durationPerImage) return;
    m_durationPerImage = std::clamp(v, 0.1f, 30.0f);
    saveSettings();
    emit settingsChanged();
}

void ProjectModel::setTransitionDuration(float v) {
    if (v == m_transitionDuration) return;
    m_transitionDuration = std::clamp(v, 0.0f, 10.0f);
    saveSettings();
    emit settingsChanged();
}

void ProjectModel::setOutputWidth(int v) {
    if (v == m_outputWidth) return;
    m_outputWidth = std::clamp(v, 16, 7680);
    saveSettings();
    emit settingsChanged();
}

void ProjectModel::setOutputHeight(int v) {
    if (v == m_outputHeight) return;
    m_outputHeight = std::clamp(v, 16, 4320);
    saveSettings();
    emit settingsChanged();
}

void ProjectModel::setLockAspectRatio(bool v) {
    m_lockAspectRatio = v;
    saveSettings();
    emit settingsChanged();
}

void ProjectModel::setOutputFormat(OutputFormat v) {
    if (v == m_outputFormat) return;
    m_outputFormat = v;
    saveSettings();
    emit settingsChanged();
}

void ProjectModel::setTransitionType(TransitionType v) {
    if (v == m_transitionType) return;
    m_transitionType = v;
    saveSettings();
    emit settingsChanged();
}

void ProjectModel::setEasingType(EasingType v) {
    if (v == m_easingType) return;
    m_easingType = v;
    saveSettings();
    emit settingsChanged();
}

void ProjectModel::setLoop(bool v) {
    if (v == m_loop) return;
    m_loop = v;
    saveSettings();
    emit settingsChanged();
}

void ProjectModel::setGifQuality(int v) {
    if (v == m_gifQuality) return;
    m_gifQuality = std::clamp(v, 0, 100);
    saveSettings();
    emit settingsChanged();
}

void ProjectModel::setWebpQuality(int v) {
    if (v == m_webpQuality) return;
    m_webpQuality = std::clamp(v, 0, 100);
    saveSettings();
    emit settingsChanged();
}

void ProjectModel::setScaleMode(ImageScaleMode v) {
    if (v == m_scaleMode) return;
    m_scaleMode = v;
    saveSettings();
    emit settingsChanged();
}

} // namespace Img2Gif
