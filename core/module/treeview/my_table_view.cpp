#include "my_table_view.h"
#include "core/module/treeview/basic_my_proxymodel.h"

#include <QMouseEvent>
#include <QApplication>
#include <QMimeData>
#include <QDrag>
#include "core/nostylecontrol/no_style_scrollbar.h"

My_Table_View::My_Table_View(QWidget *parent, QString *m_root_path_ptr)
    :QListView(parent)
{
    setVerticalScrollBar(new No_Style_ScrollBar(Qt::Vertical, this));
    setHorizontalScrollBar(new No_Style_ScrollBar(Qt::Horizontal, this));
    root_path_ptr = m_root_path_ptr;
    setViewMode(QListView::IconMode);
    setResizeMode(QListView::Adjust);
    setMovement(QListView::Snap);
    setGridSize(QSize(96, 96));//64 + 32
    setIconSize(QSize(64, 64));
    setWordWrap(true);
    setSelectionMode(QAbstractItemView::ExtendedSelection);
    setDragEnabled(true);
    setAcceptDrops(true);
    setDropIndicatorShown(true);
    setDefaultDropAction(Qt::CopyAction);
    setMouseTracking(true);

    this->viewport()->setMouseTracking(true);

    this->setUniformItemSizes(true);

    setTabletTracking(true);
    setSelectionRectVisible(false);//轮子造太多了

    setLayoutDirection(Qt::LeftToRight);
    setSelectionMode(QAbstractItemView::SelectionMode::ExtendedSelection);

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
My_Table_View::~My_Table_View()
{}
void My_Table_View::updateViewportForStatusBar(int bottom)
{
    QMargins m = viewportMargins();
    m.setBottom(bottom);
    setViewportMargins(m);
}
void My_Table_View::dropEvent(QDropEvent *event)
{
    QWidget::dropEvent(event);
}
void My_Table_View::dragMoveEvent(QDragMoveEvent *event)
{
    QWidget::dragMoveEvent(event);
}
void My_Table_View::dragEnterEvent(QDragEnterEvent *event)
{
    QWidget::dragEnterEvent(event);
}
void My_Table_View::dragLeaveEvent(QDragLeaveEvent *event)
{
    QWidget::dragLeaveEvent(event);
}
void My_Table_View::mousePressEvent(QMouseEvent *event)
{
    if (!indexAt(event->pos()).isValid() && !(QApplication::keyboardModifiers() & Qt::ControlModifier || QApplication::keyboardModifiers() & Qt::ShiftModifier))
    {
        if (selectionModel()) this->selectionModel()->clear();
    }
    QListView::mousePressEvent(event);
    if (event->button() == Qt::LeftButton)//不管了,先保留吧
    {
        bool bool_without_selection = indexAt(event->pos()) != indexAt(event->pos() + QPoint(0, 3))|| indexAt(event->pos()) != indexAt(event->pos() - QPoint(0, 3)) || (QApplication::keyboardModifiers() & Qt::ControlModifier || QApplication::keyboardModifiers() & Qt::ShiftModifier);
        QModelIndexList result = {};
        if (!bool_without_selection)
        {
            if (selectionModel())
            {
                QItemSelection selection = selectionModel()->selection();
                for (const QItemSelectionRange &range : selection)
                {
                    QModelIndex topLeft = range.topLeft();
                    QModelIndex bottomRight = range.bottomRight();
                    for (int row = topLeft.row(); row <= bottomRight.row(); ++row)
                    {
                        for (int col = topLeft.column(); col <= bottomRight.column(); ++col)
                        {
                            QModelIndex idx = selectionModel()->model()->index(row, col, topLeft.parent());
                            if (idx.isValid())
                            {
                                result << idx;
                            }
                        }
                    }
                }
            }
        }
        if (bool_without_selection || result.isEmpty())
        {
            setup_rubber = true;
            origin_pos = event->pos();
            m_rubberBand->setGeometry(QRect(origin_pos, QSize()));
            m_rubberBand->show();
        }
        else
        {
            setup_rubber = false;
            m_rubberBand->hide();
        }
    }
}
void My_Table_View::mouseReleaseEvent(QMouseEvent *event)
{
    QListView::mouseReleaseEvent(event);
    if (event->button() == Qt::LeftButton && setup_rubber)
    {
        setup_rubber = false;
        m_rubberBand->hide();
    }
}
void My_Table_View::mouseMoveEvent(QMouseEvent *event)
{
    if (event->buttons() & Qt::LeftButton && F_model && proxyModel && selectionModel())
    {
        if (setup_rubber && m_rubberBand->isVisible())
        {
            QRect rect = QRect(origin_pos, event->pos()).normalized();
            m_rubberBand->setGeometry(rect);
            QListView::mouseMoveEvent(event);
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
                    for (int col = topLeft.column(); col <= bottomRight.column(); ++col)
                    {
                        QModelIndex idx = selectionModel()->model()->index(row, col, topLeft.parent());
                        if (idx.isValid())
                        {
                            selectedList << idx;
                        }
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
void My_Table_View::enterEvent(QEvent *event)
{
    QWidget::enterEvent(event);
}
void My_Table_View::wheelEvent(QWheelEvent *event)
{
    if (QGuiApplication::queryKeyboardModifiers() & Qt::ControlModifier)
    {
        int delta = event->angleDelta().y();
        if (delta != 0)
        {
            int newSize = iconSize().width() + (delta > 0 ? 4 : -4);
            newSize = qBound(4, newSize, 1024);
            setIconSize(QSize(newSize, newSize));
            setGridSize(QSize(newSize + 32, newSize + 32));
            event->accept();
            return;
        }
    }
    QListView::wheelEvent(event);
}
void My_Table_View::backToPath()
{
    if (this->selectionModel())
    {
        this->setRootIndex(proxyModel->mapFromSource(F_model->index(*root_path_ptr)));
    }
}
