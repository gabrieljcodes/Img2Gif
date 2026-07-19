#include "ExportDialog.h"

#include <QVBoxLayout>
#include <QHBoxLayout>

namespace Img2Gif {

ExportDialog::ExportDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle("Exporting Animation");
    setFixedSize(420, 180);
    setModal(true);
    setupUI();
}

void ExportDialog::setupUI() {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(12);

    m_phaseLabel = new QLabel("Preparing...");
    m_phaseLabel->setStyleSheet("font-size: 15px; font-weight: bold; color: #8898ff;");
    layout->addWidget(m_phaseLabel);

    m_progressBar = new QProgressBar;
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_progressBar->setTextVisible(true);
    layout->addWidget(m_progressBar);

    m_detailLabel = new QLabel("");
    m_detailLabel->setStyleSheet("color: #a0a0af; font-size: 12px;");
    layout->addWidget(m_detailLabel);

    layout->addStretch();

    // Buttons
    auto* btnLayout = new QHBoxLayout;
    btnLayout->addStretch();

    m_cancelButton = new QPushButton("Cancel");
    connect(m_cancelButton, &QPushButton::clicked, this, [this]() {
        emit cancelRequested();
        reject();
    });
    btnLayout->addWidget(m_cancelButton);

    m_closeButton = new QPushButton("Close");
    m_closeButton->setVisible(false);
    connect(m_closeButton, &QPushButton::clicked, this, &QDialog::accept);
    btnLayout->addWidget(m_closeButton);

    layout->addLayout(btnLayout);
}

void ExportDialog::setRenderProgress(int current, int total) {
    m_phaseLabel->setText("Rendering frames...");
    int pct = (total > 0) ? (current * 100 / total) : 0;
    m_progressBar->setValue(pct);
    m_detailLabel->setText(QString("Frame %1 of %2").arg(current).arg(total));
}

void ExportDialog::setEncodeProgress(int current, int total) {
    m_phaseLabel->setText("Encoding...");
    int pct = (total > 0) ? (current * 100 / total) : 0;
    m_progressBar->setValue(pct);
    m_detailLabel->setText(QString("Frame %1 of %2").arg(current).arg(total));
}

void ExportDialog::setFinished(bool success, const QString& errorMessage) {
    if (success) {
        m_phaseLabel->setText("✓ Export complete!");
        m_phaseLabel->setStyleSheet("font-size: 15px; font-weight: bold; color: #66cc88;");
        m_progressBar->setValue(100);
        m_detailLabel->setText("Animation saved successfully.");
    } else {
        m_phaseLabel->setText("✗ Export failed");
        m_phaseLabel->setStyleSheet("font-size: 15px; font-weight: bold; color: #ff5a5a;");
        m_detailLabel->setText(errorMessage);
    }

    m_cancelButton->setVisible(false);
    m_closeButton->setVisible(true);
}

} // namespace Img2Gif
