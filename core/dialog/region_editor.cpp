#include "region_editor.h"

#include <QPainter>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QDialogButtonBox>
#include <QSpinBox>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QtMath>

namespace
{

class Rect_Edit_Dialog : public QDialog
{
public:
    Rect_Edit_Dialog(QWidget *parent, const XRectangle &r, QSize targetSize)
        : QDialog(parent)
    {
        setWindowTitle(tr("数值编辑矩形"));
        QFormLayout *form = new QFormLayout;

        m_x = new QSpinBox;
        m_x->setRange(0, targetSize.width());
        m_x->setValue(r.x);
        form->addRow(tr("X:"), m_x);

        m_y = new QSpinBox;
        m_y->setRange(0, targetSize.height());
        m_y->setValue(r.y);
        form->addRow(tr("Y:"), m_y);

        m_w = new QSpinBox;
        m_w->setRange(1, targetSize.width());
        m_w->setValue(r.width);
        form->addRow(tr("宽:"), m_w);

        m_h = new QSpinBox;
        m_h->setRange(1, targetSize.height());
        m_h->setValue(r.height);
        form->addRow(tr("高:"), m_h);

        QDialogButtonBox *box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        connect(box, &QDialogButtonBox::accepted, this, &QDialog::accept);
        connect(box, &QDialogButtonBox::rejected, this, &QDialog::reject);

        QVBoxLayout *main = new QVBoxLayout;
        main->addLayout(form);
        main->addWidget(box);
        setLayout(main);
    }
    XRectangle rect() const
    {
        XRectangle r;
        r.x = static_cast<short>(m_x->value());
        r.y = static_cast<short>(m_y->value());
        r.width = static_cast<unsigned short>(m_w->value());
        r.height = static_cast<unsigned short>(m_h->value());
        return r;
    }
private:
    QSpinBox *m_x = nullptr;
    QSpinBox *m_y = nullptr;
    QSpinBox *m_w = nullptr;
    QSpinBox *m_h = nullptr;
};

} // namespace

Region_Canvas::Region_Canvas(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(480, 360);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setAutoFillBackground(true);
    QPalette pal = palette();
    pal.setColor(QPalette::Window, QColor(40, 40, 40));
    setPalette(pal);
}
void Region_Canvas::setTargetSize(QSize size)
{
    m_targetSize = size;
    update();
}
QSize Region_Canvas::targetSize() const
{
    return m_targetSize;
}
void Region_Canvas::setRects(const QVector<XRectangle> &rects)
{
    m_rects = rects;
    update();
}
QVector<XRectangle> Region_Canvas::rects() const
{
    return m_rects;
}
void Region_Canvas::clearRects()
{
    m_rects.clear();
    update();
}
QRect Region_Canvas::calcDisplayRect() const
{
    if (m_targetSize.isEmpty())
    {
        return QRect();
    }
    int margin = 20;
    int availW = width() - 2 * margin;
    int availH = height() - 2 * margin;
    if (availW <= 0 || availH <= 0)
    {
        return QRect();
    }
    double sx = static_cast<double>(availW) / m_targetSize.width();
    double sy = static_cast<double>(availH) / m_targetSize.height();
    double s = qMin(sx, sy);
    int w = static_cast<int>(m_targetSize.width() * s);
    int h = static_cast<int>(m_targetSize.height() * s);
    int x = (width() - w) / 2;
    int y = (height() - h) / 2;
    return QRect(x, y, w, h);
}
QPoint Region_Canvas::widgetToTarget(const QPoint &p) const
{
    QRect dr = calcDisplayRect();
    if (dr.isEmpty() || m_targetSize.isEmpty())
    {
        return QPoint(0, 0);
    }
    double sx = static_cast<double>(m_targetSize.width()) / dr.width();
    double sy = static_cast<double>(m_targetSize.height()) / dr.height();
    int x = static_cast<int>((p.x() - dr.left()) * sx);
    int y = static_cast<int>((p.y() - dr.top()) * sy);
    x = qBound(0, x, m_targetSize.width());
    y = qBound(0, y, m_targetSize.height());
    return QPoint(x, y);
}
QRect Region_Canvas::targetRectToWidget(const XRectangle &r) const
{
    QRect dr = calcDisplayRect();
    if (dr.isEmpty() || m_targetSize.isEmpty())
    {
        return QRect();
    }
    double sx = static_cast<double>(dr.width()) / m_targetSize.width();
    double sy = static_cast<double>(dr.height()) / m_targetSize.height();
    int x = dr.left() + static_cast<int>(r.x * sx);
    int y = dr.top() + static_cast<int>(r.y * sy);
    int w = static_cast<int>(r.width * sx);
    int h = static_cast<int>(r.height * sy);
    if (w < 1)
    {
        w = 1;
    }
    if (h < 1)
    {
        h = 1;
    }
    return QRect(x, y, w, h);
}
int Region_Canvas::hitTestHandle(const QRect &widgetRect, const QPoint &pos) const
{
    int tol = 6;
    QPoint pts[8] = {
        widgetRect.topLeft(),
        QPoint(widgetRect.center().x(), widgetRect.top()),
        QPoint(widgetRect.right(), widgetRect.top()),
        QPoint(widgetRect.right(), widgetRect.center().y()),
        widgetRect.bottomRight(),
        QPoint(widgetRect.center().x(), widgetRect.bottom()),
        QPoint(widgetRect.left(), widgetRect.bottom()),
        QPoint(widgetRect.left(), widgetRect.center().y())
    };
    for (int i = 0; i < 8; ++i)
    {
        QRect hr(pts[i].x() - tol, pts[i].y() - tol, tol * 2, tol * 2);
        if (hr.contains(pos))
        {
            return i;
        }
    }
    return -1;
}
int Region_Canvas::hitTest(const QPoint &widgetPos, int *outHandle) const
{
    if (outHandle)
    {
        *outHandle = -1;
    }
    // 先命中手柄
    for (int i = m_rects.size() - 1; i >= 0; --i)
    {
        QRect wr = targetRectToWidget(m_rects[i]);
        int h = hitTestHandle(wr, widgetPos);
        if (h >= 0)
        {
            if (outHandle)
            {
                *outHandle = h;
            }
            return i;
        }
    }
    // 再命中内部
    for (int i = m_rects.size() - 1; i >= 0; --i)
    {
        QRect wr = targetRectToWidget(m_rects[i]);
        if (wr.contains(widgetPos))
        {
            return i;
        }
    }
    return -1;
}
void Region_Canvas::updateCursorForPos(const QPoint &pos)
{
    int handle = -1;
    int idx = hitTest(pos, &handle);
    if (idx >= 0 && handle >= 0)
    {
        switch (handle)
        {
        case 0:
        case 4:
            setCursor(Qt::SizeFDiagCursor);
            return;
        case 2:
        case 6:
            setCursor(Qt::SizeBDiagCursor);
            return;
        case 1:
        case 5:
            setCursor(Qt::SizeVerCursor);
            return;
        case 3:
        case 7:
            setCursor(Qt::SizeHorCursor);
            return;
        default:
            break;
        }
    }
    if (idx >= 0)
    {
        setCursor(Qt::SizeAllCursor);
        return;
    }
    setCursor(Qt::ArrowCursor);
}
void Region_Canvas::commitActiveRect(int x1, int y1, int x2, int y2)
{
    if (m_activeIndex < 0 || m_activeIndex >= m_rects.size())
    {
        return;
    }
    int nx1 = qMin(x1, x2);
    int ny1 = qMin(y1, y2);
    int nx2 = qMax(x1, x2);
    int ny2 = qMax(y1, y2);

    nx1 = qBound(0, nx1, m_targetSize.width());
    ny1 = qBound(0, ny1, m_targetSize.height());
    nx2 = qBound(0, nx2, m_targetSize.width());
    ny2 = qBound(0, ny2, m_targetSize.height());

    if (nx2 - nx1 < 1)
    {
        nx2 = nx1 + 1;
    }
    if (ny2 - ny1 < 1)
    {
        ny2 = ny1 + 1;
    }
    if (nx2 > m_targetSize.width())
    {
        nx2 = m_targetSize.width();
        nx1 = nx2 - 1;
    }
    if (ny2 > m_targetSize.height())
    {
        ny2 = m_targetSize.height();
        ny1 = ny2 - 1;
    }

    XRectangle &r = m_rects[m_activeIndex];
    r.x = static_cast<short>(nx1);
    r.y = static_cast<short>(ny1);
    r.width = static_cast<unsigned short>(nx2 - nx1);
    r.height = static_cast<unsigned short>(ny2 - ny1);
}
void Region_Canvas::applyResize(const QPoint &tp)
{
    int x1 = m_originalTargetRect.left();
    int y1 = m_originalTargetRect.top();
    int x2 = m_originalTargetRect.left() + m_originalTargetRect.width();
    int y2 = m_originalTargetRect.top() + m_originalTargetRect.height();

    switch (m_activeHandle)
    {
    case 0:
        x1 = tp.x();
        y1 = tp.y();
        break;
    case 1:
        y1 = tp.y();
        break;
    case 2:
        x2 = tp.x();
        y1 = tp.y();
        break;
    case 3:
        x2 = tp.x();
        break;
    case 4:
        x2 = tp.x();
        y2 = tp.y();
        break;
    case 5:
        y2 = tp.y();
        break;
    case 6:
        x1 = tp.x();
        y2 = tp.y();
        break;
    case 7:
        x1 = tp.x();
        break;
    default:
        return;
    }
    commitActiveRect(x1, y1, x2, y2);
}
void Region_Canvas::paintEvent(QPaintEvent *event)
{
    (void) event;
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, false);

    QRect dr = calcDisplayRect();
    if (dr.isEmpty())
    {
        painter.setPen(Qt::white);
        painter.drawText(rect(), Qt::AlignCenter, tr("无有效目标尺寸"));
        return;
    }

    // 目标窗口背景
    painter.fillRect(dr, QColor(70, 70, 70));
    painter.setPen(QPen(QColor(140, 140, 140), 1));
    painter.drawRect(dr.adjusted(0, 0, -1, -1));

    // 网格
    painter.setPen(QPen(QColor(95, 95, 95), 1, Qt::DotLine));
    for (int i = 1; i < 10; ++i)
    {
        int gx = dr.left() + dr.width() * i / 10;
        int gy = dr.top() + dr.height() * i / 10;
        painter.drawLine(gx, dr.top(), gx, dr.bottom());
        painter.drawLine(dr.left(), gy, dr.right(), gy);
    }

    // 已有遮罩矩形
    for (int i = 0; i < m_rects.size(); ++i)
    {
        QRect r = targetRectToWidget(m_rects[i]);
        bool active = (m_mode == Drag_Moving || m_mode == Drag_Resizing) && i == m_activeIndex;
        if (active)
        {
            painter.setPen(QPen(QColor(255, 190, 60), 2));
            painter.setBrush(QColor(255, 190, 60, 90));
        }
        else
        {
            painter.setPen(QPen(QColor(90, 210, 130), 2));
            painter.setBrush(QColor(90, 210, 130, 70));
        }
        painter.drawRect(r);

        painter.setPen(QPen(QColor(230, 255, 230), 1));
        painter.drawText(r.adjusted(2, 2, -2, -2), Qt::AlignTop | Qt::AlignLeft,
                         QString("%1,%2 %3x%4")
                             .arg(m_rects[i].x)
                             .arg(m_rects[i].y)
                             .arg(m_rects[i].width)
                             .arg(m_rects[i].height));
    }

    // Ctrl 按住时绘制手柄
    if (m_ctrlPressed)
    {
        for (int i = 0; i < m_rects.size(); ++i)
        {
            QRect r = targetRectToWidget(m_rects[i]);
            QPoint pts[8] = {
                r.topLeft(),
                QPoint(r.center().x(), r.top()),
                QPoint(r.right(), r.top()),
                QPoint(r.right(), r.center().y()),
                r.bottomRight(),
                QPoint(r.center().x(), r.bottom()),
                QPoint(r.left(), r.bottom()),
                QPoint(r.left(), r.center().y())
            };
            for (int h = 0; h < 8; ++h)
            {
                QRect hr(pts[h].x() - 4, pts[h].y() - 4, 8, 8);
                painter.setPen(QPen(Qt::black, 1));
                painter.setBrush(QColor(255, 255, 255));
                painter.drawRect(hr);
            }
        }
    }

    // 正在拖拽的新矩形
    if (m_mode == Drag_Drawing)
    {
        QRect r = QRect(m_dragStart, m_dragEnd).normalized();
        painter.setPen(QPen(QColor(255, 210, 90), 2, Qt::DashLine));
        painter.setBrush(QColor(255, 210, 90, 70));
        painter.drawRect(r);
    }

    // 顶部提示
    painter.setPen(Qt::white);
    painter.drawText(dr.adjusted(0, -22, 0, 0), Qt::AlignLeft | Qt::AlignVCenter,
                     tr("左键拖拽画矩形; Ctrl+拖拽移动/缩放; 双击数值编辑; 右键删除"));
}
void Region_Canvas::mousePressEvent(QMouseEvent *event)
{
    QRect dr = calcDisplayRect();
    if (dr.isEmpty())
    {
        return;
    }

    bool ctrl = (event->modifiers() & Qt::ControlModifier) != 0;
    if (ctrl != m_ctrlPressed)
    {
        m_ctrlPressed = ctrl;
        update();
    }
    setFocus(Qt::MouseFocusReason);

    // 右键: 删除
    if (event->button() == Qt::RightButton)
    {
        QPoint tp = widgetToTarget(event->pos());
        for (int i = m_rects.size() - 1; i >= 0; --i)
        {
            const XRectangle &r = m_rects.at(i);
            int rx1 = r.x;
            int ry1 = r.y;
            int rx2 = r.x + r.width;
            int ry2 = r.y + r.height;
            if (tp.x() >= rx1 && tp.x() < rx2 && tp.y() >= ry1 && tp.y() < ry2)
            {
                m_rects.remove(i);
                update();
                return;
            }
        }
        return;
    }

    if (event->button() != Qt::LeftButton)
    {
        return;
    }

    // Ctrl 按住: 编辑
    if (ctrl)
    {
        int handle = -1;
        int idx = hitTest(event->pos(), &handle);
        if (idx < 0)
        {
            return;
        }
        m_activeIndex = idx;
        if (handle >= 0)
        {
            m_mode = Drag_Resizing;
            m_activeHandle = handle;
            const XRectangle &r = m_rects[idx];
            m_originalTargetRect = QRect(r.x, r.y, r.width, r.height);
        }
        else
        {
            m_mode = Drag_Moving;
            QPoint tp = widgetToTarget(event->pos());
            m_moveOffset = QPoint(tp.x() - m_rects[idx].x, tp.y() - m_rects[idx].y);
        }
        update();
        return;
    }

    // 普通: 绘制
    if (!dr.contains(event->pos()))
    {
        return;
    }
    m_mode = Drag_Drawing;
    m_dragStart = event->pos();
    m_dragEnd = event->pos();
    update();
}
void Region_Canvas::mouseMoveEvent(QMouseEvent *event)
{
    bool ctrl = (event->modifiers() & Qt::ControlModifier) != 0;
    if (ctrl != m_ctrlPressed)
    {
        m_ctrlPressed = ctrl;
        update();
    }

    if (m_mode == Drag_None)
    {
        if (m_ctrlPressed)
        {
            updateCursorForPos(event->pos());
        }
        else
        {
            setCursor(Qt::CrossCursor);
        }
        return;
    }

    if (m_mode == Drag_Drawing)
    {
        m_dragEnd = event->pos();
        update();
        return;
    }

    if (m_mode == Drag_Moving)
    {
        QPoint tp = widgetToTarget(event->pos());
        int nx = tp.x() - m_moveOffset.x();
        int ny = tp.y() - m_moveOffset.y();
        XRectangle &r = m_rects[m_activeIndex];
        nx = qBound(0, nx, m_targetSize.width() - r.width);
        ny = qBound(0, ny, m_targetSize.height() - r.height);
        r.x = static_cast<short>(nx);
        r.y = static_cast<short>(ny);
        update();
        return;
    }

    if (m_mode == Drag_Resizing)
    {
        QPoint tp = widgetToTarget(event->pos());
        applyResize(tp);
        update();
        return;
    }
}
void Region_Canvas::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton)
    {
        return;
    }

    if (m_mode == Drag_Drawing)
    {
        QRect r = QRect(m_dragStart, m_dragEnd).normalized();
        m_mode = Drag_None;
        if (r.width() < 3 || r.height() < 3)
        {
            update();
            return;
        }
        QRect dr = calcDisplayRect();
        if (dr.isEmpty())
        {
            update();
            return;
        }
        QPoint p1 = widgetToTarget(r.topLeft());
        QPoint p2 = widgetToTarget(r.bottomRight() + QPoint(1, 1));
        int x1 = qMin(p1.x(), p2.x());
        int y1 = qMin(p1.y(), p2.y());
        int x2 = qMax(p1.x(), p2.x());
        int y2 = qMax(p1.y(), p2.y());
        if (x2 - x1 < 1 || y2 - y1 < 1)
        {
            update();
            return;
        }
        XRectangle rect;
        rect.x = static_cast<short>(x1);
        rect.y = static_cast<short>(y1);
        rect.width = static_cast<unsigned short>(x2 - x1);
        rect.height = static_cast<unsigned short>(y2 - y1);
        m_rects.append(rect);
        update();
        return;
    }

    if (m_mode == Drag_Moving || m_mode == Drag_Resizing)
    {
        m_mode = Drag_None;
        m_activeIndex = -1;
        m_activeHandle = -1;
        update();
        return;
    }
}
void Region_Canvas::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton)
    {
        return;
    }
    if (calcDisplayRect().isEmpty())
    {
        return;
    }

    int idx = hitTest(event->pos(), nullptr);
    if (idx < 0)
    {
        return;
    }

    Rect_Edit_Dialog dlg(this, m_rects[idx], m_targetSize);
    if (dlg.exec() == QDialog::Accepted)
    {
        m_rects[idx] = dlg.rect();
        update();
    }
}
void Region_Canvas::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Control && !m_ctrlPressed)
    {
        m_ctrlPressed = true;
        update();
    }
    QWidget::keyPressEvent(event);
}
void Region_Canvas::keyReleaseEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Control)
    {
        m_ctrlPressed = false;
        update();
    }
    QWidget::keyReleaseEvent(event);
}

Region_Editor_Dialog::Region_Editor_Dialog(QWidget *parent, QSize targetSize,
                                           const QVector<XRectangle> &initRects)
    : QDialog(parent)
{
    setWindowTitle(tr("可视化遮罩编辑器"));
    resize(680, 540);
    m_canvas = new Region_Canvas(this);
    m_canvas->setTargetSize(targetSize);
    m_canvas->setRects(initRects);
    initUI();
}
QVector<XRectangle> Region_Editor_Dialog::rects() const
{
    return m_canvas->rects();
}
void Region_Editor_Dialog::initUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *hint = new QLabel(tr("可视化设置遮罩区域:\n"
                                 "  · 左键拖拽 = 新增矩形\n"
                                 "  · Ctrl + 拖拽矩形内部 = 移动\n"
                                 "  · Ctrl + 拖拽边缘/角手柄 = 缩放\n"
                                 "  · 双击矩形 = 数值编辑\n"
                                 "  · 右键点击矩形 = 删除\n"
                                 "遮罩与圆角会取交集显示。"), this);
    mainLayout->addWidget(hint);

    mainLayout->addWidget(m_canvas, 1);

    QHBoxLayout *btnLayout = new QHBoxLayout();
    QPushButton *clearBtn = new QPushButton(tr("清除全部"), this);
    QPushButton *undoBtn = new QPushButton(tr("撤销最后一个"), this);
    QDialogButtonBox *box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    btnLayout->addWidget(clearBtn);
    btnLayout->addWidget(undoBtn);
    btnLayout->addStretch();
    btnLayout->addWidget(box);
    mainLayout->addLayout(btnLayout);

    connect(clearBtn, &QPushButton::clicked, this, [this]()
    {
        m_canvas->clearRects();
    });
    connect(undoBtn, &QPushButton::clicked, this, [this]()
    {
        QVector<XRectangle> r = m_canvas->rects();
        if (!r.isEmpty())
        {
            r.removeLast();
            m_canvas->setRects(r);
        }
    });
    connect(box, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(box, &QDialogButtonBox::rejected, this, &QDialog::reject);
}
