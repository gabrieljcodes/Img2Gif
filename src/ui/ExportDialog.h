#pragma once

#include <QDialog>
#include <QProgressBar>
#include <QLabel>
#include <QPushButton>

namespace Img2Gif {

/// Modal progress dialog shown during export.
class ExportDialog : public QDialog {
    Q_OBJECT

public:
    explicit ExportDialog(QWidget* parent = nullptr);

    void setRenderProgress(int current, int total);
    void setEncodeProgress(int current, int total);
    void setFinished(bool success, const QString& errorMessage);

signals:
    void cancelRequested();

private:
    void setupUI();

    QLabel*       m_phaseLabel;
    QProgressBar* m_progressBar;
    QLabel*       m_detailLabel;
    QPushButton*  m_cancelButton;
    QPushButton*  m_closeButton;
};

} // namespace Img2Gif
