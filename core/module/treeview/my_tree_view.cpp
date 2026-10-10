#include "my_tree_view.h"
#include "core/module/treeview/basic_my_proxymodel.h"

#include <QMouseEvent>
#include <QApplication>
#include <QMimeData>
#include <QDrag>
#include <QScrollBar>
#include <QHeaderView>
#include "core/nostylecontrol/no_style_scrollbar.h"

My_Tree_View::My_Tree_View(QWidget *parent, QString *m_root_path_ptr)
    :QTreeView(parent)
{
    setVerticalScrollBar(new No_Style_ScrollBar(Qt::Vertical, this));
    setHorizontalScrollBar(new No_Style_ScrollBar(Qt::Horizontal, this));
    root_path_ptr = m_root_path_ptr;
    setDragDropMode(QAbstractItemView::NoDragDrop);
    setMouseTracking(true);
    setTabletTracking(true);

    this->viewport()->setMouseTracking(true);

    setLayoutDirection(Qt::LeftToRight);
    setSelectionMode(QAbstractItemView::SelectionMode::ExtendedSelection);

    setIconSize(QSize(24, 24));
    setIndentation(24);
    setAnimated(true);
    setSortingEnabled(true);
    header()->setSortIndicator(0, Qt::SortOrder::AscendingOrder);
    setUniformRowHeights(true);

    verticalScrollBar()->setStyleSheet("QScrollBar:vertical{border:none;background:rgba(0,0,0,0);width:8px;margin:0px0px0px0px;}"
                                       "QScrollBar::handle:vertical{background:rgba(0,0,0,75);border-radius:4px;min-height:20px;}"
                                       "QScrollBar::handle:vertical:hover{background:rgba(0,0,0,125);}"
                                       "QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0px;}"
                                       "QScrollBar::add-page:vertical,QScrollBar::sub-page:vertical{background:none;}");
    horizontalScrollBar()->setStyleSheet("QScrollBar:horizontal{border:none;background:rgba(0,0,0,0);height:8px;margin:0px0px0px0px;}"
                                         "QScrollBar::handle:horizontal{background:rgba(0,0,0,75);border-radius:4px;min-width:20px;}"
                                         "QScrollBar::handle:horizontal:hover{background:rgba(0,0,0,125);}"
                                         "QScrollBar::add-line:horizontal,QScrollBar::sub-line:horizontal{width:0px;}"
                                         "QScrollBar::add-page:horizontal,QScrollBar::sub-page:horizontal{background:none;}");
}
My_Tree_View::~My_Tree_View()
{
    if (hasFocus())
    {
        clearFocus();
    }
    setFocusPolicy(Qt::NoFocus);
}
void My_Tree_View::updateViewportForStatusBar(int bottom)
{
    QMargins m = viewportMargins();
    m.setBottom(bottom);
    setViewportMargins(m);
}
void My_Tree_View::dropEvent(QDropEvent *event)
{
    QWidget::dropEvent(event);
}
void My_Tree_View::dragMoveEvent(QDragMoveEvent *event)
{
    QWidget::dragMoveEvent(event);
}
void My_Tree_View::dragEnterEvent(QDragEnterEvent *event)
{
    QWidget::dragEnterEvent(event);
}
void My_Tree_View::dragLeaveEvent(QDragLeaveEvent *event)
{
    QWidget::dragLeaveEvent(event);
}
void My_Tree_View::mousePressEvent(QMouseEvent *event)
{
    if (!indexAt(event->pos()).isValid() && !(QApplication::keyboardModifiers() & Qt::ControlModifier || QApplication::keyboardModifiers() & Qt::ShiftModifier))
    {
        if (selectionModel()) this->selectionModel()->clear();
    }
    QTreeView::mousePressEvent(event);
    if (event->button() == Qt::LeftButton)
    {
        if (indexAt(event->pos()) != indexAt(event->pos() + QPoint(0, 3)) || indexAt(event->pos()) != indexAt(event->pos() - QPoint(0, 3))|| (selectionModel() && selectionModel()->selectedRows(0).isEmpty()) || (QApplication::keyboardModifiers() & Qt::ControlModifier || QApplication::keyboardModifiers() & Qt::ShiftModifier))
        {
            setup_rubber = true;
            origin_pos = event->pos();
            m_rubberBand->setGeometry(QRect(origin_pos + QPoint(0, this->header()->height()), QSize()));
            m_rubberBand->show();
        }
        else
        {
            setup_rubber = false;
            m_rubberBand->hide();
        }
    }
}
void My_Tree_View::mouseReleaseEvent(QMouseEvent *event)
{
    QTreeView::mouseReleaseEvent(event);
    if (event->button() == Qt::LeftButton && setup_rubber)
    {
        setup_rubber = false;
        m_rubberBand->hide();
    }
}
bool My_Tree_View::yIntersects(const QRect &r1, const QRect &r2)
{
    return !(r1.bottom() < r2.top() || r2.bottom() < r1.top());
}
void My_Tree_View::mouseMoveEvent(QMouseEvent *event)
{
    if (event->buttons() & Qt::LeftButton && F_model && proxyModel && selectionModel())
    {
        if (setup_rubber && m_rubberBand->isVisible())
        {
            QRect rect = QRect(origin_pos + QPoint(0, this->header()->height()), event->pos() + QPoint(0, this->header()->height())).normalized();
            m_rubberBand->setGeometry(rect);
            QTreeView::mouseMoveEvent(event);
            QModelIndexList select_list = this->selectionModel()->selectedRows(0);
            if (select_list.count() == 1)
            {
                QRect item_rect = visualRect(select_list[0]);
                item_rect.translate(0, this->header()->height());
                if (!My_Tree_View::yIntersects(item_rect, m_rubberBand->geometry()))
                {
                    this->selectionModel()->clear();
                }
            }
        }
        else
        {
            QModelIndexList selectedList;
            QItemSelection selection = selectionModel()->selection();
            for (const QItemSelectionRange &range : selection)
            {
                QModelIndex topLeft = range.topLeft();
                QModelIndex bottomRight = range.bottomRight();
                for (int row = topLeft.row(); row <= bottomRight.row(); ++row)
                {
                    QModelIndex idx = selectionModel()->model()->index(row, 0, topLeft.parent());
                    if (idx.isValid())
                    {
                        selectedList << idx;
                    }
                }
            }

            if (!selectedList.isEmpty())
            {
                QList<QUrl> urls;
                for (int i = 0; i < selectedList.count(); ++i)
                {
                    urls.append(QUrl::fromLocalFile(F_model->filePath(proxyModel->mapToSource(selectedList[i]))));
                }
                QMimeData *mimeData = new QMimeData;
                mimeData->setUrls(urls);
                QDrag *drag = new QDrag(this);
                drag->setMimeData(mimeData);
                drag->setPixmap(proxyModel->getIcon(selectedList[0]).pixmap(50, 50));
                drag->setHotSpot(QPoint(25,25));
                drag->exec(Qt::MoveAction | Qt::CopyAction, Qt::CopyAction);
            }
        }
    }
    QWidget::mouseMoveEvent(event);//不喜欢QTreeView自实现的移动
}
void My_Tree_View::enterEvent(QEvent *event)
{
    QWidget::enterEvent(event);
}
void My_Tree_View::wheelEvent(QWheelEvent *event)
{
    if (QGuiApplication::queryKeyboardModifiers() & Qt::ControlModifier)
    {
        if (event->angleDelta().y() != 0)
        {
            int angle = event->angleDelta().ry();
            if (angle < 0)
            {
                if (this->indentation() > 4 && this->font().pointSize() > 4)
                {
                    this->setIndentation(this->indentation() - 4);
                    this->setIconSize(this->iconSize() - QSize(4, 4));
                    QFont new_font = this->font();
                    new_font.setPointSize(new_font.pointSize() - 4);
                    this->setFont(new_font);
                }
            }
            else
            {
                this->setIndentation(this->indentation() + 4);
                this->setIconSize(this->iconSize() + QSize(4, 4));
                QFont new_font = this->font();
                new_font.setPointSize(new_font.pointSize() + 4);
                this->setFont(new_font);
            }
        }
    }
    QTreeView::wheelEvent(event);
}
void My_Tree_View::backToPath()
{
    if (this->selectionModel())
    {
        this->setRootIndex(proxyModel->mapFromSource(F_model->index(*root_path_ptr)));
    }
}
