#include "ProjectModel.h"

#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <algorithm>

namespace Img2Gif {

ProjectModel::ProjectModel(QObject* parent)
    : QObject(parent)
{
    loadSettings();
}

// ─────────────────────────────────────────────────────────────────────────────
// Image list management
// ─────────────────────────────────────────────────────────────────────────────

bool ProjectModel::isSupportedImage(const QString& path) {
    QFileInfo fi(path);
    QString ext = fi.suffix().toLower();
    return ext == "png" || ext == "jpg" || ext == "jpeg" || ext == "bmp" || ext == "tga";
}

void ProjectModel::addFiles(const QStringList& filePaths) {
    bool added = false;
    for (const auto& path : filePaths) {
        if (isSupportedImage(path)) {
            m_imagePaths.append(path);
            added = true;
        }
    }
    if (added) {
        emit imagesChanged();
    }
}

void ProjectModel::clearAll() {
    if (m_imagePaths.isEmpty()) return;
    m_imagePaths.clear();
    emit imagesChanged();
}

void ProjectModel::loadFolder(const QString& folderPath) {
    QDir dir(folderPath);
    if (!dir.exists()) return;

    static const QStringList filters = {
        "*.png", "*.jpg", "*.jpeg", "*.bmp", "*.tga",
        "*.PNG", "*.JPG", "*.JPEG", "*.BMP", "*.TGA",
    };

    QFileInfoList entries = dir.entryInfoList(filters, QDir::Files, QDir::Name);

    m_imagePaths.clear();
    m_imagePaths.reserve(entries.size());
    for (const auto& fi : entries) {
        m_imagePaths.append(fi.absoluteFilePath());
    }

    // Natural sort: ensure "img2" comes before "img10"
    std::sort(m_imagePaths.begin(), m_imagePaths.end(),
              [](const QString& a, const QString& b) {
                  return QFileInfo(a).fileName()
                         .compare(QFileInfo(b).fileName(), Qt::CaseInsensitive) < 0;
              });

    emit imagesChanged();
}

void ProjectModel::moveImage(int from, int to) {
    if (from < 0 || from >= m_imagePaths.size()) return;
    if (to   < 0 || to   >= m_imagePaths.size()) return;
    m_imagePaths.move(from, to);
    emit imagesChanged();
}

void ProjectModel::removeImage(int index) {
    if (index < 0 || index >= m_imagePaths.size()) return;
    m_imagePaths.removeAt(index);
    emit imagesChanged();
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
