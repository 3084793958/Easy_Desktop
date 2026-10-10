#include "annotation_selection_box.h"
#include <QtMath>

Annotation_SelectionBox::Annotation_SelectionBox()
{}
void Annotation_SelectionBox::setBounds(const QRectF &pageBounds)
{
    m_bounds = pageBounds;
}
QRectF Annotation_SelectionBox::bounds() const
{
    return m_bounds;
}
Annotation_SelectionBox::Mode Annotation_SelectionBox::mode() const
{
    return m_mode;
}
void Annotation_SelectionBox::setMode(Mode m)
{
    m_mode = m;
}
void Annotation_SelectionBox::cycleScaleRotateMode()
{
    if (m_mode == Mode::Scale)
    {
        m_mode = Mode::Rotate;
    }
    else if (m_mode == Mode::Rotate)
    {
        m_mode = Mode::Scale;
    }
    else
    {
        m_mode = Mode::Scale;
    }
}
void Annotation_SelectionBox::toggleCornerMode()
{
    if (m_mode == Mode::Corner)
    {
        m_mode = Mode::Scale;
    }
    else
    {
        m_mode = Mode::Corner;
    }
}
QPointF Annotation_SelectionBox::handlePos(Handle h) const
{
    const QRectF &r = m_bounds;
    switch (h)
    {
    case Handle::TopLeft:
    {
        return r.topLeft();
    }
    case Handle::Top:
    {
        return QPointF(r.center().x(), r.top());
    }
    case Handle::TopRight:
    {
        return r.topRight();
    }
    case Handle::Right:
    {
        return QPointF(r.right(), r.center().y());
    }
    case Handle::BottomRight:
    {
        return r.bottomRight();
    }
    case Handle::Bottom:
    {
        return QPointF(r.center().x(), r.bottom());
    }
    case Handle::BottomLeft:
    {
        return r.bottomLeft();
    }
    case Handle::Left:
    {
        return QPointF(r.left(), r.center().y());
    }
    case Handle::Inside:
    {
        return r.center();
    }
    default:
    {
        return QPointF();
    }
    }
}
Annotation_SelectionBox::Handle Annotation_SelectionBox::hitTest(
    const QPointF &pagePos, qreal tolerance) const
{
    if (!m_bounds.isValid() || m_bounds.isEmpty())
    {
        return Handle::None;
    }
    if (tolerance <= 0.0)
    {
        tolerance = 1.0;
    }
    auto near = [&](const QPointF &p) -> bool
    {
        return qAbs(pagePos.x() - p.x()) <= tolerance
            && qAbs(pagePos.y() - p.y()) <= tolerance;
    };
    if (near(handlePos(Handle::TopLeft)))
    {
        return Handle::TopLeft;
    }
    if (near(handlePos(Handle::Top)))
    {
        return Handle::Top;
    }
    if (near(handlePos(Handle::TopRight)))
    {
        return Handle::TopRight;
    }
    if (near(handlePos(Handle::Right)))
    {
        return Handle::Right;
    }
    if (near(handlePos(Handle::BottomRight)))
    {
        return Handle::BottomRight;
    }
    if (near(handlePos(Handle::Bottom)))
    {
        return Handle::Bottom;
    }
    if (near(handlePos(Handle::BottomLeft)))
    {
        return Handle::BottomLeft;
    }
    if (near(handlePos(Handle::Left)))
    {
        return Handle::Left;
    }
    if (m_bounds.contains(pagePos))
    {
        return Handle::Inside;
    }
    return Handle::None;
}
void Annotation_SelectionBox::beginDrag(Handle h, const QPointF &pagePos)
{
    m_activeHandle = h;
    m_startPos = pagePos;
    m_currentPos = pagePos;
    m_dragging = true;
    m_lastDelta = DragDelta();
    m_startBounds = m_bounds;   // 冻结:拖动期间 computeDelta 用这个
}
void Annotation_SelectionBox::updateDrag(const QPointF &pagePos)
{
    if (!m_dragging)
    {
        return;
    }
    m_currentPos = pagePos;
    m_lastDelta = computeDelta(pagePos);
}
void Annotation_SelectionBox::endDrag()
{
    m_dragging = false;
    m_activeHandle = Handle::None;
}
void Annotation_SelectionBox::cancelDrag()
{
    m_dragging = false;
    m_activeHandle = Handle::None;
    m_lastDelta = DragDelta();
}
bool Annotation_SelectionBox::isDragging() const
{
    return m_dragging;
}
Annotation_SelectionBox::Handle Annotation_SelectionBox::activeHandle() const
{
    return m_activeHandle;
}
Annotation_SelectionBox::DragDelta Annotation_SelectionBox::lastDelta() const
{
    return m_lastDelta;
}
Annotation_SelectionBox::DragDelta Annotation_SelectionBox::computeDelta(const QPointF &pagePos) const
{
    DragDelta d;
    if (m_activeHandle == Handle::None)
    {
        return d;
    }
    // 用冻结的 start bounds,避免拖动过程中框变化引起抖动
    const QRectF &b = m_startBounds;
    const QPointF start = m_startPos;
    const QPointF cur = pagePos;
    const QPointF delta = cur - start;
    const QPointF c = b.center();

    if (m_mode == Mode::Rotate)
    {
        if (m_activeHandle == Handle::Inside)
        {
            d.translate = delta;
            d.anchor = c;
            return d;
        }
        const qreal angleStart = qAtan2(start.y() - c.y(), start.x() - c.x());
        const qreal angleCur = qAtan2(cur.y() - c.y(), cur.x() - c.x());
        d.angleDelta = qRadiansToDegrees(angleCur - angleStart);
        d.anchor = c;
        return d;
    }

    if (m_activeHandle == Handle::Inside)
    {
        d.translate = delta;
        d.anchor = c;
        return d;
    }
    const qreal sw = b.width();
    const qreal sh = b.height();
    if (sw <= 0.0 || sh <= 0.0)
    {
        return d;
    }
    QPointF anchor = c;
    qreal sx = 1.0;
    qreal sy = 1.0;
    const bool uniform = (m_mode == Mode::Scale);
    switch (m_activeHandle)
    {
    case Handle::TopLeft:
    {
        anchor = b.bottomRight();
        sx = (anchor.x() - cur.x()) / (anchor.x() - b.left());
        sy = (anchor.y() - cur.y()) / (anchor.y() - b.top());
        if (uniform)
        {
            sx = sy = (sx + sy) / 2.0;
        }
        break;
    }
    case Handle::Top:
    {
        anchor = QPointF(c.x(), b.bottom());
        sy = (anchor.y() - cur.y()) / (anchor.y() - b.top());
        break;
    }
    case Handle::TopRight:
    {
        anchor = b.bottomLeft();
        sx = (cur.x() - anchor.x()) / (b.right() - anchor.x());
        sy = (anchor.y() - cur.y()) / (anchor.y() - b.top());
        if (uniform)
        {
            sx = sy = (sx + sy) / 2.0;
        }
        break;
    }
    case Handle::Right:
    {
        anchor = QPointF(b.left(), c.y());
        sx = (cur.x() - anchor.x()) / (b.right() - anchor.x());
        break;
    }
    case Handle::BottomRight:
    {
        anchor = b.topLeft();
        sx = (cur.x() - anchor.x()) / (b.right() - anchor.x());
        sy = (cur.y() - anchor.y()) / (b.bottom() - anchor.y());
        if (uniform)
        {
            sx = sy = (sx + sy) / 2.0;
        }
        break;
    }
    case Handle::Bottom:
    {
        anchor = QPointF(c.x(), b.top());
        sy = (cur.y() - anchor.y()) / (b.bottom() - anchor.y());
        break;
    }
    case Handle::BottomLeft:
    {
        anchor = b.topRight();
        sx = (anchor.x() - cur.x()) / (anchor.x() - b.left());
        sy = (cur.y() - anchor.y()) / (b.bottom() - anchor.y());
        if (uniform)
        {
            sx = sy = (sx + sy) / 2.0;
        }
        break;
    }
    case Handle::Left:
    {
        anchor = QPointF(b.right(), c.y());
        sx = (anchor.x() - cur.x()) / (anchor.x() - b.left());
        break;
    }
    default:
    {
        return d;
    }
    }
    if (sx <= 0.01)
    {
        sx = 0.01;
    }
    if (sy <= 0.01)
    {
        sy = 0.01;
    }
    d.scaleX = sx;
    d.scaleY = sy;
    d.anchor = anchor;
    return d;
}
void Annotation_SelectionBox::paint(QPainter &painter,
                                    const std::function<QPointF(const QPointF &)> &mapPageToViewport,
                                    qreal handleSize) const
{
    if (!m_bounds.isValid() || m_bounds.isEmpty() || !mapPageToViewport)
    {
        return;
    }
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QPolygonF outline({
        mapPageToViewport(m_bounds.topLeft()),
        mapPageToViewport(m_bounds.topRight()),
        mapPageToViewport(m_bounds.bottomRight()),
        mapPageToViewport(m_bounds.bottomLeft())
    });

    QColor lineColor;
    QColor handleFill;
    Qt::PenStyle lineStyle = Qt::DashLine;

    switch (m_mode)
    {
    case Mode::Scale:
    {
        lineColor  = QColor(0, 150, 255);
        handleFill = QColor(0, 150, 255);
        lineStyle  = Qt::DashLine;
        break;
    }
    case Mode::Rotate:
    {
        lineColor  = QColor(255, 120, 0);
        handleFill = QColor(255, 120, 0);
        lineStyle  = Qt::SolidLine;
        break;
    }
    case Mode::Corner:
    {
        lineColor  = QColor(0, 200, 100);
        handleFill = QColor(0, 200, 100);
        lineStyle  = Qt::DashDotLine;
        break;
    }
    }

    QPen pen(lineColor, 1, lineStyle);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    painter.drawPolygon(outline);

    const qreal half = handleSize / 2.0;
    painter.setBrush(handleFill);
    painter.setPen(QPen(Qt::white, 1));

    const Handle handles[8] = {
        Handle::TopLeft, Handle::Top, Handle::TopRight, Handle::Right,
        Handle::BottomRight, Handle::Bottom, Handle::BottomLeft, Handle::Left
    };
    for (int i = 0; i < 8; ++i)
    {
        const QPointF p = mapPageToViewport(handlePos(handles[i]));
        switch (m_mode)
        {
        case Mode::Scale:
        {
            painter.drawRect(QRectF(p.x() - half, p.y() - half, handleSize, handleSize));
            break;
        }
        case Mode::Rotate:
        {
            // 圆点:半径 1.25 * half,视觉上与方块面积相当
            const qreal r = half * 1.25;
            painter.drawEllipse(p, r, r);
            break;
        }
        case Mode::Corner:
        {
            // 菱形:半对角线 1.4 * half,视觉上与方块面积相当
            const qreal d = half * 1.4;
            QPolygonF diamond;
            diamond << QPointF(p.x(),     p.y() - d)
                    << QPointF(p.x() + d, p.y())
                    << QPointF(p.x(),     p.y() + d)
                    << QPointF(p.x() - d, p.y());
            painter.drawPolygon(diamond);
            break;
        }
        }
    }
    painter.restore();
}
