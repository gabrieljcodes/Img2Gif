#pragma once

#include "core/ProjectModel.h"

#include <QWidget>
#include <QListWidget>
#include <QHash>
#include <QSpinBox>

namespace Img2Gif {

/// Left sidebar: thumbnail list of loaded images with drag-to-reorder.
class ImageListPanel : public QWidget {
    Q_OBJECT

public:
    explicit ImageListPanel(ProjectModel* model, QWidget* parent = nullptr);

    /// Refresh the list from the model.
    void refresh();

signals:
    void imageSelected(int index);

private:
    void setupUI();
    void onSelectionChanged(int row);
    void onContextMenu(const QPoint& pos);

    ProjectModel* m_model;
    QListWidget*  m_listWidget;
    QHash<QString, QIcon> m_thumbnailCache;

    QWidget* m_itemPropsPanel;
    QSpinBox* m_loopSpinBox;
    int m_selectedIndex = -1;
};

} // namespace Img2Gif
