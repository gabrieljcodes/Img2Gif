#pragma once

#include "core/ProjectModel.h"

#include <QWidget>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QCheckBox>
#include <QSlider>
#include <QLabel>
#include <QPushButton>

namespace Img2Gif {

/// Right sidebar: all animation configuration controls.
class SettingsPanel : public QWidget {
    Q_OBJECT

public:
    explicit SettingsPanel(ProjectModel* model, QWidget* parent = nullptr);

signals:
    void exportRequested();

private:
    void setupUI();
    void syncFromModel();
    void connectSignals();

    ProjectModel* m_model;

    // Controls
    QSpinBox*       m_fpsSpinBox;
    QDoubleSpinBox* m_durationSpinBox;
    QDoubleSpinBox* m_transitionDurationSpinBox;
    QSpinBox*       m_widthSpinBox;
    QSpinBox*       m_heightSpinBox;
    QCheckBox*      m_lockAspectCheckBox;
    QComboBox*      m_formatComboBox;
    QComboBox*      m_transitionComboBox;
    QComboBox*      m_easingComboBox;
    QComboBox*      m_scaleModeCombo;
    QCheckBox*      m_loopCheckBox;
    QSlider*        m_gifQualitySlider;
    QLabel*         m_gifQualityLabel;
    QWidget*        m_gifQualityGroup;

    QSlider*        m_webpQualitySlider;
    QLabel*         m_webpQualityLabel;
    QWidget*        m_webpQualityGroup;

    QPushButton*    m_exportButton;
};

} // namespace Img2Gif
