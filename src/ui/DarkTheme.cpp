#include "DarkTheme.h"

#include <QPalette>
#include <QFont>
#include <QFontDatabase>

namespace Img2Gif {

void applyDarkTheme(QApplication& app) {
    // ── Palette ──────────────────────────────────────────────────────────
    QPalette darkPalette;

    const QColor bgDark      (24,  24,  30);
    const QColor bgMid       (32,  32,  40);
    const QColor bgLight     (44,  44,  54);
    const QColor bgHighlight (58,  58,  72);
    const QColor accent      (110, 132, 255);   // soft blue-purple
    const QColor accentLight (140, 160, 255);
    const QColor textPrimary (230, 230, 240);
    const QColor textSecondary(160, 160, 175);
    const QColor textDisabled(100, 100, 115);
    const QColor danger      (255, 90,  90);

    darkPalette.setColor(QPalette::Window,          bgMid);
    darkPalette.setColor(QPalette::WindowText,      textPrimary);
    darkPalette.setColor(QPalette::Base,             bgDark);
    darkPalette.setColor(QPalette::AlternateBase,    bgLight);
    darkPalette.setColor(QPalette::ToolTipBase,      bgLight);
    darkPalette.setColor(QPalette::ToolTipText,      textPrimary);
    darkPalette.setColor(QPalette::Text,             textPrimary);
    darkPalette.setColor(QPalette::Button,           bgLight);
    darkPalette.setColor(QPalette::ButtonText,       textPrimary);
    darkPalette.setColor(QPalette::BrightText,       danger);
    darkPalette.setColor(QPalette::Link,             accent);
    darkPalette.setColor(QPalette::Highlight,        accent);
    darkPalette.setColor(QPalette::HighlightedText,  QColor(255, 255, 255));

    darkPalette.setColor(QPalette::Disabled, QPalette::WindowText,  textDisabled);
    darkPalette.setColor(QPalette::Disabled, QPalette::Text,        textDisabled);
    darkPalette.setColor(QPalette::Disabled, QPalette::ButtonText,  textDisabled);
    darkPalette.setColor(QPalette::Disabled, QPalette::Highlight,   bgHighlight);

    app.setPalette(darkPalette);

    // ── Stylesheet ───────────────────────────────────────────────────────
    app.setStyleSheet(QStringLiteral(R"(
        /* ── Global ─────────────────────────────────────────────────── */
        * {
            font-size: 13px;
        }

        QMainWindow {
            background-color: #20202a;
        }

        /* ── Group Boxes ────────────────────────────────────────────── */
        QGroupBox {
            border: 1px solid #3a3a48;
            border-radius: 8px;
            margin-top: 14px;
            padding: 12px 8px 8px 8px;
            background-color: #24242f;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            padding: 2px 10px;
            color: #8898ff;
            font-weight: bold;
        }

        /* ── Buttons ────────────────────────────────────────────────── */
        QPushButton {
            background-color: #2c2c38;
            border: 1px solid #3a3a48;
            border-radius: 6px;
            padding: 7px 18px;
            color: #e6e6f0;
            font-weight: 500;
        }
        QPushButton:hover {
            background-color: #3a3a4c;
            border-color: #6e84ff;
        }
        QPushButton:pressed {
            background-color: #6e84ff;
            color: #ffffff;
        }
        QPushButton:disabled {
            background-color: #22222c;
            color: #646473;
            border-color: #2c2c38;
        }

        QPushButton#exportButton {
            background-color: #6e84ff;
            color: #ffffff;
            font-weight: bold;
            font-size: 14px;
            padding: 10px 24px;
            border: none;
            border-radius: 8px;
        }
        QPushButton#exportButton:hover {
            background-color: #8ca0ff;
        }
        QPushButton#exportButton:pressed {
            background-color: #5568cc;
        }

        /* ── Spin Boxes ─────────────────────────────────────────────── */
        QSpinBox, QDoubleSpinBox {
            background-color: #1a1a1e;
            border: 1px solid #3a3a48;
            border-radius: 5px;
            padding: 4px 8px;
            color: #e6e6f0;
        }
        QSpinBox:focus, QDoubleSpinBox:focus {
            border-color: #6e84ff;
        }

        /* ── Combo Boxes ────────────────────────────────────────────── */
        QComboBox {
            background-color: #1a1a1e;
            border: 1px solid #3a3a48;
            border-radius: 5px;
            padding: 5px 10px;
            color: #e6e6f0;
        }
        QComboBox:hover {
            border-color: #6e84ff;
        }
        QComboBox QAbstractItemView {
            background-color: #24242f;
            border: 1px solid #3a3a48;
            selection-background-color: #6e84ff;
            selection-color: #ffffff;
        }
        QComboBox::drop-down {
            border: none;
            padding-right: 8px;
        }

        /* ── Sliders ────────────────────────────────────────────────── */
        QSlider::groove:horizontal {
            border: none;
            height: 6px;
            background: #2c2c38;
            border-radius: 3px;
        }
        QSlider::handle:horizontal {
            background: #6e84ff;
            border: none;
            width: 16px;
            height: 16px;
            margin: -5px 0;
            border-radius: 8px;
        }
        QSlider::handle:horizontal:hover {
            background: #8ca0ff;
        }
        QSlider::sub-page:horizontal {
            background: #6e84ff;
            border-radius: 3px;
        }

        /* ── Check Boxes ────────────────────────────────────────────── */
        QCheckBox {
            spacing: 8px;
            color: #e6e6f0;
        }
        QCheckBox::indicator {
            width: 18px;
            height: 18px;
            border-radius: 4px;
            border: 1px solid #3a3a48;
            background-color: #1a1a1e;
        }
        QCheckBox::indicator:checked {
            background-color: #6e84ff;
            border-color: #6e84ff;
        }

        /* ── Labels ─────────────────────────────────────────────────── */
        QLabel {
            color: #e6e6f0;
        }
        QLabel#sectionLabel {
            color: #8898ff;
            font-weight: bold;
            font-size: 12px;
        }

        /* ── Scroll Bars ────────────────────────────────────────────── */
        QScrollBar:vertical {
            background: #1a1a1e;
            width: 10px;
            border-radius: 5px;
        }
        QScrollBar::handle:vertical {
            background: #3a3a48;
            min-height: 30px;
            border-radius: 5px;
        }
        QScrollBar::handle:vertical:hover {
            background: #6e84ff;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0;
        }

        QScrollBar:horizontal {
            background: #1a1a1e;
            height: 10px;
            border-radius: 5px;
        }
        QScrollBar::handle:horizontal {
            background: #3a3a48;
            min-width: 30px;
            border-radius: 5px;
        }
        QScrollBar::handle:horizontal:hover {
            background: #6e84ff;
        }
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
            width: 0;
        }

        /* ── List Widget ────────────────────────────────────────────── */
        QListWidget {
            background-color: #1a1a1e;
            border: 1px solid #2c2c38;
            border-radius: 6px;
            outline: none;
        }
        QListWidget::item {
            padding: 4px;
            border-radius: 4px;
        }
        QListWidget::item:selected {
            background-color: #6e84ff;
            color: #ffffff;
        }
        QListWidget::item:hover:!selected {
            background-color: #2c2c38;
        }

        /* ── Progress Bar ───────────────────────────────────────────── */
        QProgressBar {
            background-color: #1a1a1e;
            border: 1px solid #2c2c38;
            border-radius: 8px;
            text-align: center;
            color: #e6e6f0;
            font-weight: bold;
            height: 22px;
        }
        QProgressBar::chunk {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                                        stop:0 #6e84ff, stop:1 #8ca0ff);
            border-radius: 7px;
        }

        /* ── Separator ──────────────────────────────────────────────── */
        QFrame[frameShape="4"] { /* HLine */
            color: #2c2c38;
            max-height: 1px;
        }

        /* ── Tool Tips ──────────────────────────────────────────────── */
        QToolTip {
            background-color: #2c2c38;
            color: #e6e6f0;
            border: 1px solid #3a3a48;
            border-radius: 4px;
            padding: 4px 8px;
        }

        /* ── Menu Bar ───────────────────────────────────────────────── */
        QMenuBar {
            background-color: #1a1a1e;
            border-bottom: 1px solid #2c2c38;
            color: #e6e6f0;
            padding: 2px;
        }
        QMenuBar::item:selected {
            background-color: #6e84ff;
            border-radius: 4px;
        }
        QMenu {
            background-color: #24242f;
            border: 1px solid #3a3a48;
            border-radius: 4px;
            padding: 4px;
        }
        QMenu::item {
            padding: 6px 24px;
            border-radius: 4px;
        }
        QMenu::item:selected {
            background-color: #6e84ff;
            color: #ffffff;
        }

        /* ── Status Bar ─────────────────────────────────────────────── */
        QStatusBar {
            background-color: #1a1a1e;
            border-top: 1px solid #2c2c38;
            color: #a0a0af;
        }
    )"));
}

} // namespace Img2Gif
