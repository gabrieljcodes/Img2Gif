#include "ImageListPanel.h"
#include "core/Image.h"

#include <QVBoxLayout>
#include <QLabel>
#include <QFileInfo>
#include <QMenu>
#include <QPixmap>
#include <QIcon>
#include <QHBoxLayout>
#include <QSpinBox>

namespace Img2Gif {

ImageListPanel::ImageListPanel(ProjectModel* model, QWidget* parent)
    : QWidget(parent)
    , m_model(model)
{
    setupUI();
    connect(m_model, &ProjectModel::imagesChanged, this, &ImageListPanel::refresh);
}

void ImageListPanel::setupUI() {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(6);

    auto* titleLabel = new QLabel("Images");
    titleLabel->setObjectName("sectionLabel");
    titleLabel->setStyleSheet("font-size: 14px; font-weight: bold; color: #8898ff;");
    layout->addWidget(titleLabel);

    m_listWidget = new QListWidget;
    m_listWidget->setIconSize(QSize(120, 120));
    m_listWidget->setSpacing(4);
    m_listWidget->setDragDropMode(QAbstractItemView::InternalMove);
    m_listWidget->setDefaultDropAction(Qt::MoveAction);
    m_listWidget->setContextMenuPolicy(Qt::CustomContextMenu);
    m_listWidget->setMinimumWidth(180);

    connect(m_listWidget, &QListWidget::currentRowChanged,
            this, &ImageListPanel::onSelectionChanged);

    connect(m_listWidget, &QListWidget::customContextMenuRequested,
            this, &ImageListPanel::onContextMenu);

    // Handle drag-drop reorder
    connect(m_listWidget->model(), &QAbstractItemModel::rowsMoved,
            this, [this](const QModelIndex&, int from, int, const QModelIndex&, int to) {
                m_model->moveImage(from, to > from ? to - 1 : to);
            });

    layout->addWidget(m_listWidget, 1);

    m_itemPropsPanel = new QWidget;
    auto* propsLayout = new QHBoxLayout(m_itemPropsPanel);
    propsLayout->setContentsMargins(4, 4, 4, 4);
    propsLayout->addWidget(new QLabel("Loops:"));
    m_loopSpinBox = new QSpinBox;
    m_loopSpinBox->setRange(1, 999);
    propsLayout->addWidget(m_loopSpinBox);
    propsLayout->addStretch(1);
    
    connect(m_loopSpinBox, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int val) {
        if (m_selectedIndex >= 0 && m_selectedIndex < m_model->itemCount()) {
            m_model->setItemLoopCount(m_selectedIndex, val);
        }
    });
    
    layout->addWidget(m_itemPropsPanel);
    m_itemPropsPanel->hide();

    setFixedWidth(220);
}

void ImageListPanel::refresh() {
    int oldRow = m_listWidget->currentRow();
    m_listWidget->clear();

    const auto& items = m_model->items();

    // Remove stale cache entries
    QHash<QString, QIcon> newCache;

    for (int i = 0; i < items.size(); ++i) {
        const auto& itemData = items[i];
        QString path = itemData.originalPath;
        QFileInfo fi(path);
        QIcon icon;

        if (m_thumbnailCache.contains(path)) {
            icon = m_thumbnailCache[path];
        } else {
            QString thumbPath = path;
            if (itemData.isAnimation && !itemData.extractedFramePaths.isEmpty()) {
                thumbPath = itemData.extractedFramePaths.first();
            }
            // Load thumbnail using our own Image loader to ensure formats work
            Image img = Image::fromFile(thumbPath);
            QPixmap thumb;
            if (img.isNull()) {
                thumb = QPixmap(120, 120);
                thumb.fill(Qt::darkGray);
            } else {
                int w = img.width();
                int h = img.height();
                int maxDim = 120;
                if (w > 0 && h > 0) {
                    if (w > h) {
                        h = std::max(1, h * maxDim / w);
                        w = maxDim;
                    } else {
                        w = std::max(1, w * maxDim / h);
                        h = maxDim;
                    }
                } else {
                    w = maxDim; h = maxDim;
                }
                
                // resized() to exact scaled dimensions, then convert
                // ImageScaleMode::Stretch (default/value 0 usually) is safe because w/h matches aspect ratio
                QImage qimg = img.resized(w, h).toQImage().copy();
                thumb = QPixmap::fromImage(qimg);
            }
            icon = QIcon(thumb);
        }
        
        newCache.insert(path, icon);

        auto* item = new QListWidgetItem(icon, fi.fileName());
        item->setToolTip(path);
        m_listWidget->addItem(item);
    }
    
    m_thumbnailCache = std::move(newCache);
    
    if (oldRow >= 0 && oldRow < m_listWidget->count()) {
        m_listWidget->setCurrentRow(oldRow);
    }
}

void ImageListPanel::onSelectionChanged(int row) {
    m_selectedIndex = row;
    emit imageSelected(row);

    if (row >= 0 && row < m_model->itemCount()) {
        const auto& item = m_model->items()[row];
        if (item.isAnimation) {
            m_loopSpinBox->blockSignals(true);
            m_loopSpinBox->setValue(item.loopCount);
            m_loopSpinBox->blockSignals(false);
            m_itemPropsPanel->show();
            return;
        }
    }
    m_itemPropsPanel->hide();
}

void ImageListPanel::onContextMenu(const QPoint& pos) {
    QListWidgetItem* item = m_listWidget->itemAt(pos);
    if (!item) return;

    int index = m_listWidget->row(item);

    QMenu menu(this);

    QAction* moveUp   = menu.addAction("Move Up");
    QAction* moveDown = menu.addAction("Move Down");
    menu.addSeparator();
    QAction* remove   = menu.addAction("Remove");

    moveUp->setEnabled(index > 0);
    moveDown->setEnabled(index < m_listWidget->count() - 1);

    QAction* chosen = menu.exec(m_listWidget->mapToGlobal(pos));
    if (chosen == moveUp) {
        m_model->moveImage(index, index - 1);
    } else if (chosen == moveDown) {
        m_model->moveImage(index, index + 1);
    } else if (chosen == remove) {
        m_model->removeImage(index);
    }
}

} // namespace Img2Gif
