#include "SettingsPanel.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QFrame>
#include <QScrollArea>

namespace Img2Gif {

SettingsPanel::SettingsPanel(ProjectModel* model, QWidget* parent)
    : QWidget(parent)
    , m_model(model)
{
    setupUI();
    syncFromModel();
    connectSignals();
}

void SettingsPanel::setupUI() {
    // Wrap everything in a scroll area for small screens
    auto* outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(0, 0, 0, 0);

    auto* scrollArea = new QScrollArea;
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    auto* container = new QWidget;
    auto* layout = new QVBoxLayout(container);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(8);

    // ── Animation Settings ───────────────────────────────────────────────
    auto* animGroup = new QGroupBox("Animation");
    auto* animLayout = new QVBoxLayout(animGroup);
    animLayout->setSpacing(6);

    // FPS
    {
        auto* row = new QHBoxLayout;
        row->addWidget(new QLabel("FPS:"));
        m_fpsSpinBox = new QSpinBox;
        m_fpsSpinBox->setKeyboardTracking(false);
        m_fpsSpinBox->setRange(1, 60);
        m_fpsSpinBox->setSuffix(" fps");
        row->addWidget(m_fpsSpinBox);
        animLayout->addLayout(row);
    }

    // Duration per image
    {
        auto* row = new QHBoxLayout;
        row->addWidget(new QLabel("Duration:"));
        m_durationSpinBox = new QDoubleSpinBox;
        m_durationSpinBox->setKeyboardTracking(false);
        m_durationSpinBox->setRange(0.1, 30.0);
        m_durationSpinBox->setSingleStep(0.1);
        m_durationSpinBox->setSuffix(" s");
        m_durationSpinBox->setDecimals(1);
        row->addWidget(m_durationSpinBox);
        animLayout->addLayout(row);
    }

    layout->addWidget(animGroup);

    // ── Transition ───────────────────────────────────────────────────────
    auto* transGroup = new QGroupBox("Transition");
    auto* transLayout = new QVBoxLayout(transGroup);
    transLayout->setSpacing(6);

    // Effect
    {
        auto* row = new QHBoxLayout;
        row->addWidget(new QLabel("Effect:"));
        m_transitionComboBox = new QComboBox;
        m_transitionComboBox->addItem("None",       static_cast<int>(TransitionType::None));
        m_transitionComboBox->addItem("Fade In",    static_cast<int>(TransitionType::FadeIn));
        m_transitionComboBox->addItem("Fade Out",   static_cast<int>(TransitionType::FadeOut));
        m_transitionComboBox->addItem("Crossfade",  static_cast<int>(TransitionType::Crossfade));
        m_transitionComboBox->addItem("Zoom In",    static_cast<int>(TransitionType::ZoomIn));
        m_transitionComboBox->addItem("Zoom Out",   static_cast<int>(TransitionType::ZoomOut));
        m_transitionComboBox->addItem("Pan Left",   static_cast<int>(TransitionType::PanLeft));
        m_transitionComboBox->addItem("Pan Right",  static_cast<int>(TransitionType::PanRight));
        m_transitionComboBox->addItem("Pan Up",     static_cast<int>(TransitionType::PanUp));
        m_transitionComboBox->addItem("Pan Down",   static_cast<int>(TransitionType::PanDown));
        m_transitionComboBox->addItem("Rotation",   static_cast<int>(TransitionType::Rotation));
        row->addWidget(m_transitionComboBox);
        transLayout->addLayout(row);
    }

    // Transition duration
    {
        auto* row = new QHBoxLayout;
        row->addWidget(new QLabel("Duration:"));
        m_transitionDurationSpinBox = new QDoubleSpinBox;
        m_transitionDurationSpinBox->setKeyboardTracking(false);
        m_transitionDurationSpinBox->setRange(0.0, 10.0);
        m_transitionDurationSpinBox->setSingleStep(0.1);
        m_transitionDurationSpinBox->setSuffix(" s");
        m_transitionDurationSpinBox->setDecimals(1);
        row->addWidget(m_transitionDurationSpinBox);
        transLayout->addLayout(row);
    }

    // Easing
    {
        auto* row = new QHBoxLayout;
        row->addWidget(new QLabel("Easing:"));
        m_easingComboBox = new QComboBox;
        m_easingComboBox->addItem("Linear",       static_cast<int>(EasingType::Linear));
        m_easingComboBox->addItem("Ease In",      static_cast<int>(EasingType::EaseIn));
        m_easingComboBox->addItem("Ease Out",     static_cast<int>(EasingType::EaseOut));
        m_easingComboBox->addItem("Ease In-Out",  static_cast<int>(EasingType::EaseInOut));
        m_easingComboBox->addItem("Cubic In",     static_cast<int>(EasingType::EaseInCubic));
        m_easingComboBox->addItem("Cubic Out",    static_cast<int>(EasingType::EaseOutCubic));
        m_easingComboBox->addItem("Cubic In-Out", static_cast<int>(EasingType::EaseInOutCubic));
        row->addWidget(m_easingComboBox);
        transLayout->addLayout(row);
    }

    layout->addWidget(transGroup);

    // ── Output ───────────────────────────────────────────────────────────
    auto* outputGroup = new QGroupBox("Output");
    auto* outputLayout = new QVBoxLayout(outputGroup);
    outputLayout->setSpacing(6);

    // Resolution
    {
        auto* row = new QHBoxLayout;
        row->addWidget(new QLabel("W:"));
        m_widthSpinBox = new QSpinBox;
        m_widthSpinBox->setKeyboardTracking(false);
        m_widthSpinBox->setRange(16, 7680);
        m_widthSpinBox->setSuffix(" px");
        row->addWidget(m_widthSpinBox);

        auto* swapBtn = new QPushButton(QString::fromUtf8("\xE2\x87\x84"));
        swapBtn->setFixedWidth(28);
        swapBtn->setStyleSheet("padding: 0; font-size: 18px; font-weight: bold;");
        swapBtn->setToolTip("Swap Width and Height");
        connect(swapBtn, &QPushButton::clicked, this, [this]() {
            int w = m_widthSpinBox->value();
            int h = m_heightSpinBox->value();
            m_widthSpinBox->setValue(h);
            m_heightSpinBox->setValue(w);
            m_model->setOutputWidth(h);
            m_model->setOutputHeight(w);
        });
        row->addWidget(swapBtn);

        row->addWidget(new QLabel("H:"));
        m_heightSpinBox = new QSpinBox;
        m_heightSpinBox->setKeyboardTracking(false);
        m_heightSpinBox->setRange(16, 4320);
        m_heightSpinBox->setSuffix(" px");
        row->addWidget(m_heightSpinBox);
        outputLayout->addLayout(row);
    }

    // Lock aspect ratio
    {
        m_lockAspectCheckBox = new QCheckBox("Lock aspect ratio");
        outputLayout->addWidget(m_lockAspectCheckBox);
    }

    // Scale Mode
    {
        auto* row = new QHBoxLayout;
        row->addWidget(new QLabel("Scale Mode:"));
        m_scaleModeCombo = new QComboBox;
        m_scaleModeCombo->addItem("Fit (Bars)",  static_cast<int>(ImageScaleMode::Fit));
        m_scaleModeCombo->addItem("Stretch", static_cast<int>(ImageScaleMode::Stretch));
        m_scaleModeCombo->addItem("Zoom (Crop)", static_cast<int>(ImageScaleMode::Crop));
        row->addWidget(m_scaleModeCombo);
        outputLayout->addLayout(row);
    }

    // Format
    {
        auto* row = new QHBoxLayout;
        row->addWidget(new QLabel("Format:"));
        m_formatComboBox = new QComboBox;
        m_formatComboBox->addItem("GIF",  static_cast<int>(OutputFormat::GIF));
        m_formatComboBox->addItem("WebP", static_cast<int>(OutputFormat::WebP));
        m_formatComboBox->addItem("APNG", static_cast<int>(OutputFormat::APNG));
        row->addWidget(m_formatComboBox);
        outputLayout->addLayout(row);
    }

    // Loop
    {
        m_loopCheckBox = new QCheckBox("Loop animation");
        outputLayout->addWidget(m_loopCheckBox);
    }

    layout->addWidget(outputGroup);

    // ── GIF Quality ──────────────────────────────────────────────────────
    m_gifQualityGroup = new QWidget;
    auto* gifQLayout = new QVBoxLayout(m_gifQualityGroup);
    gifQLayout->setContentsMargins(0, 0, 0, 0);
    gifQLayout->setSpacing(4);

    auto* gifGroup = new QGroupBox("GIF Quality");
    auto* gifInnerLayout = new QVBoxLayout(gifGroup);

    {
        auto* row = new QHBoxLayout;
        m_gifQualitySlider = new QSlider(Qt::Horizontal);
        m_gifQualitySlider->setRange(0, 100);
        row->addWidget(m_gifQualitySlider);

        m_gifQualityLabel = new QLabel("80");
        m_gifQualityLabel->setFixedWidth(30);
        m_gifQualityLabel->setAlignment(Qt::AlignCenter);
        row->addWidget(m_gifQualityLabel);

        gifInnerLayout->addLayout(row);
    }

    auto* qualityHint = new QLabel("Higher = better quality, larger file size");
    qualityHint->setStyleSheet("color: #646473; font-size: 11px;");
    gifInnerLayout->addWidget(qualityHint);

    gifQLayout->addWidget(gifGroup);
    layout->addWidget(m_gifQualityGroup);

    // ── WebP Quality ──────────────────────────────────────────────────────
    m_webpQualityGroup = new QWidget;
    auto* webpQLayout = new QVBoxLayout(m_webpQualityGroup);
    webpQLayout->setContentsMargins(0, 0, 0, 0);
    webpQLayout->setSpacing(4);

    auto* webpGroup = new QGroupBox("WebP Quality");
    auto* webpInnerLayout = new QVBoxLayout(webpGroup);

    {
        auto* row = new QHBoxLayout;
        m_webpQualitySlider = new QSlider(Qt::Horizontal);
        m_webpQualitySlider->setRange(0, 100);
        row->addWidget(m_webpQualitySlider);

        m_webpQualityLabel = new QLabel("80");
        m_webpQualityLabel->setFixedWidth(30);
        m_webpQualityLabel->setAlignment(Qt::AlignCenter);
        row->addWidget(m_webpQualityLabel);

        webpInnerLayout->addLayout(row);
    }

    auto* webpQualityHint = new QLabel("Higher = better quality, 100 = lossless");
    webpQualityHint->setStyleSheet("color: #646473; font-size: 11px;");
    webpInnerLayout->addWidget(webpQualityHint);

    webpQLayout->addWidget(webpGroup);
    layout->addWidget(m_webpQualityGroup);

    // ── Spacer ───────────────────────────────────────────────────────────
    layout->addStretch(1);

    // ── Export button ────────────────────────────────────────────────────
    m_exportButton = new QPushButton("Export Animation");
    m_exportButton->setObjectName("exportButton");
    layout->addWidget(m_exportButton);

    scrollArea->setWidget(container);
    outerLayout->addWidget(scrollArea);

    setMinimumWidth(320);
}

void SettingsPanel::syncFromModel() {
    m_fpsSpinBox->setValue(m_model->fps());
    m_durationSpinBox->setValue(m_model->durationPerImage());
    m_transitionDurationSpinBox->setValue(m_model->transitionDuration());
    m_widthSpinBox->setValue(m_model->outputWidth());
    m_heightSpinBox->setValue(m_model->outputHeight());
    m_lockAspectCheckBox->setChecked(m_model->lockAspectRatio());
    m_loopCheckBox->setChecked(m_model->loop());
    m_gifQualitySlider->setValue(m_model->gifQuality());
    m_gifQualityLabel->setText(QString::number(m_model->gifQuality()));
    m_webpQualitySlider->setValue(m_model->webpQuality());
    m_webpQualityLabel->setText(QString::number(m_model->webpQuality()));

    // Set combo box to matching index
    for (int i = 0; i < m_formatComboBox->count(); ++i) {
        if (m_formatComboBox->itemData(i).toInt() == static_cast<int>(m_model->outputFormat())) {
            m_formatComboBox->setCurrentIndex(i);
            break;
        }
    }
    for (int i = 0; i < m_transitionComboBox->count(); ++i) {
        if (m_transitionComboBox->itemData(i).toInt() == static_cast<int>(m_model->transitionType())) {
            m_transitionComboBox->setCurrentIndex(i);
            break;
        }
    }
    for (int i = 0; i < m_easingComboBox->count(); ++i) {
        if (m_easingComboBox->itemData(i).toInt() == static_cast<int>(m_model->easingType())) {
            m_easingComboBox->setCurrentIndex(i);
            break;
        }
    }
    for (int i = 0; i < m_scaleModeCombo->count(); ++i) {
        if (m_scaleModeCombo->itemData(i).toInt() == static_cast<int>(m_model->scaleMode())) {
            m_scaleModeCombo->setCurrentIndex(i);
            break;
        }
    }

    // Show GIF quality only when format is GIF
    m_gifQualityGroup->setVisible(m_model->outputFormat() == OutputFormat::GIF);
    m_webpQualityGroup->setVisible(m_model->outputFormat() == OutputFormat::WebP);
}

void SettingsPanel::connectSignals() {
    connect(m_fpsSpinBox, QOverload<int>::of(&QSpinBox::valueChanged),
            m_model, &ProjectModel::setFps);

    connect(m_durationSpinBox, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, [this](double val) { m_model->setDurationPerImage(static_cast<float>(val)); });

    connect(m_transitionDurationSpinBox, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, [this](double val) { m_model->setTransitionDuration(static_cast<float>(val)); });

    connect(m_widthSpinBox, QOverload<int>::of(&QSpinBox::valueChanged),
            m_model, &ProjectModel::setOutputWidth);

    connect(m_heightSpinBox, QOverload<int>::of(&QSpinBox::valueChanged),
            m_model, &ProjectModel::setOutputHeight);

    connect(m_lockAspectCheckBox, &QCheckBox::toggled,
            m_model, &ProjectModel::setLockAspectRatio);

    connect(m_loopCheckBox, &QCheckBox::toggled,
            m_model, &ProjectModel::setLoop);

    connect(m_formatComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int idx) {
                auto format = static_cast<OutputFormat>(m_formatComboBox->itemData(idx).toInt());
                m_model->setOutputFormat(format);
                m_gifQualityGroup->setVisible(format == OutputFormat::GIF);
                m_webpQualityGroup->setVisible(format == OutputFormat::WebP);
            });

    connect(m_transitionComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int idx) {
                auto type = static_cast<TransitionType>(m_transitionComboBox->itemData(idx).toInt());
                m_model->setTransitionType(type);
            });

    connect(m_scaleModeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int idx) {
                auto type = static_cast<ImageScaleMode>(m_scaleModeCombo->itemData(idx).toInt());
                m_model->setScaleMode(type);
            });

    connect(m_easingComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int idx) {
                auto type = static_cast<EasingType>(m_easingComboBox->itemData(idx).toInt());
                m_model->setEasingType(type);
            });

    connect(m_gifQualitySlider, &QSlider::valueChanged,
            this, [this](int val) {
                m_model->setGifQuality(val);
                m_gifQualityLabel->setText(QString::number(val));
            });

    connect(m_webpQualitySlider, &QSlider::valueChanged,
            this, [this](int val) {
                m_model->setWebpQuality(val);
                m_webpQualityLabel->setText(QString::number(val));
            });

    connect(m_exportButton, &QPushButton::clicked,
            this, &SettingsPanel::exportRequested);
}

} // namespace Img2Gif
