#pragma once

#include "core/ProjectModel.h"
#include "engine/AnimationRenderer.h"

#include <QWidget>
#include <QTimer>
#include <QPushButton>
#include <QSlider>
#include <QLabel>

namespace Img2Gif {

/// Central preview widget: renders the animation in real-time using the same
/// engine as the export pipeline.
class PreviewWidget : public QWidget {
    Q_OBJECT

public:
    explicit PreviewWidget(ProjectModel* model, QWidget* parent = nullptr);

    /// Rebuild the renderer after settings/images change.
    void rebuild();

public slots:
    void play();
    void pause();
    void togglePlayPause();
    void seekToFrame(int frame);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void setupUI();
    void tick();
    void updateFrameLabel();

    ProjectModel*       m_model;
    AnimationRenderer*  m_renderer;
    QTimer*             m_timer;

    QWidget*     m_canvasArea;
    QPushButton* m_playPauseBtn;
    QSlider*     m_scrubber;
    QLabel*      m_frameLabel;

    int  m_currentFrame = 0;
    bool m_playing      = false;
    QImage m_currentQImage;
};

} // namespace Img2Gif
