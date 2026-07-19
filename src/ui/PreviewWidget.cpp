#include "PreviewWidget.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPainter>
#include <QPaintEvent>

namespace Img2Gif {

PreviewWidget::PreviewWidget(ProjectModel* model, QWidget* parent)
    : QWidget(parent)
    , m_model(model)
    , m_renderer(new AnimationRenderer(model, this))
    , m_timer(new QTimer(this))
{
    setupUI();
    connect(m_timer, &QTimer::timeout, this, &PreviewWidget::tick);
    connect(m_model, &ProjectModel::imagesChanged,  this, &PreviewWidget::rebuild);
    connect(m_model, &ProjectModel::settingsChanged, this, &PreviewWidget::rebuild);
}

void PreviewWidget::setupUI() {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    // Canvas area — acts as a spacer and geometry reference for paintEvent
    m_canvasArea = new QWidget;
    m_canvasArea->setMinimumSize(320, 240);
    m_canvasArea->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    layout->addWidget(m_canvasArea, 1);

    // Controls bar
    auto* controlsLayout = new QHBoxLayout;
    controlsLayout->setContentsMargins(8, 0, 8, 4);
    controlsLayout->setSpacing(10);

    m_playPauseBtn = new QPushButton("▶ Play");
    m_playPauseBtn->setFixedWidth(90);
    connect(m_playPauseBtn, &QPushButton::clicked,
            this, &PreviewWidget::togglePlayPause);
    controlsLayout->addWidget(m_playPauseBtn);

    m_scrubber = new QSlider(Qt::Horizontal);
    m_scrubber->setMinimum(0);
    m_scrubber->setMaximum(0);
    connect(m_scrubber, &QSlider::valueChanged, this, [this](int val) {
        if (!m_playing) {
            seekToFrame(val);
        }
    });
    connect(m_scrubber, &QSlider::sliderPressed, this, [this]() {
        if (m_playing) pause();
    });
    controlsLayout->addWidget(m_scrubber, 1);

    m_frameLabel = new QLabel("0 / 0");
    m_frameLabel->setFixedWidth(80);
    m_frameLabel->setAlignment(Qt::AlignCenter);
    m_frameLabel->setStyleSheet("color: #a0a0af; font-size: 12px;");
    controlsLayout->addWidget(m_frameLabel);

    layout->addLayout(controlsLayout);
}

void PreviewWidget::rebuild() {
    bool wasPlaying = m_playing;
    if (m_playing) pause();

    m_renderer->rebuild();
    m_currentFrame = 0;

    int total = m_renderer->totalFrames();
    m_scrubber->setMaximum(std::max(0, total - 1));
    m_scrubber->setValue(0);

    // Render frame 0 for initial display
    if (total > 0) {
        Image frame = m_renderer->renderFrame(0);
        m_currentQImage = frame.toQImage().copy(); // deep copy
    } else {
        m_currentQImage = QImage();
    }

    updateFrameLabel();
    update();

    if (wasPlaying && total > 0) play();
}

void PreviewWidget::play() {
    if (m_renderer->totalFrames() <= 0) return;
    m_playing = true;
    m_playPauseBtn->setText("⏸ Pause");
    int intervalMs = std::max(1, static_cast<int>(1000.0f / m_model->fps()));
    m_timer->start(intervalMs);
}

void PreviewWidget::pause() {
    m_playing = false;
    m_playPauseBtn->setText("▶ Play");
    m_timer->stop();
}

void PreviewWidget::togglePlayPause() {
    if (m_playing) pause(); else play();
}

void PreviewWidget::seekToFrame(int frame) {
    int total = m_renderer->totalFrames();
    if (total <= 0) return;

    m_currentFrame = frame % total;
    if (m_currentFrame < 0) m_currentFrame += total;

    Image rendered = m_renderer->renderFrame(m_currentFrame);
    m_currentQImage = rendered.toQImage().copy();

    m_scrubber->blockSignals(true);
    m_scrubber->setValue(m_currentFrame);
    m_scrubber->blockSignals(false);

    updateFrameLabel();
    update();
}

void PreviewWidget::tick() {
    int total = m_renderer->totalFrames();
    if (total <= 0) { pause(); return; }

    m_currentFrame = (m_currentFrame + 1) % total;

    Image rendered = m_renderer->renderFrame(m_currentFrame);
    m_currentQImage = rendered.toQImage().copy();

    m_scrubber->blockSignals(true);
    m_scrubber->setValue(m_currentFrame);
    m_scrubber->blockSignals(false);

    updateFrameLabel();
    update();
}

void PreviewWidget::updateFrameLabel() {
    int total = m_renderer->totalFrames();
    m_frameLabel->setText(QString("%1 / %2").arg(m_currentFrame + 1).arg(total));
}

void PreviewWidget::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.setRenderHint(QPainter::Antialiasing);

    QRect canvasRect = m_canvasArea->geometry();

    // Draw canvas background
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor("#0e0e12"));
    painter.drawRoundedRect(canvasRect, 8, 8);

    // Draw the current frame centred and scaled to fit the canvas area
    if (!m_currentQImage.isNull()) {
        QSize imgSize = m_currentQImage.size();
        imgSize.scale(canvasRect.size() - QSize(16, 16), Qt::KeepAspectRatio);

        QRect drawRect(canvasRect.center() - QPoint(imgSize.width() / 2, imgSize.height() / 2),
                       imgSize);

        // Subtle shadow/border
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(0, 0, 0, 60));
        painter.drawRoundedRect(drawRect.adjusted(-2, -2, 2, 2), 4, 4);

        painter.drawImage(drawRect, m_currentQImage);
    } else {
        // No image — draw placeholder text
        painter.setPen(QColor(100, 100, 115));
        painter.setFont(QFont("Segoe UI", 14));
        painter.drawText(canvasRect, Qt::AlignCenter,
                         "Open a folder to start\n(File → Open Folder)");
    }
}

} // namespace Img2Gif
