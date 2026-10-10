#ifndef ANNOTATION_SELECTION_BOX_H
#define ANNOTATION_SELECTION_BOX_H

#include <QPointF>
#include <QRectF>
#include <QPainter>
#include <QTransform>
#include <QPolygonF>
#include <functional>

class Annotation_SelectionBox
{
public:
    enum class Mode
    {
        Scale,
        Rotate,
        Corner
    };

    enum class Handle
    {
        None,
        TopLeft,
        Top,
        TopRight,
        Right,
        BottomRight,
        Bottom,
        BottomLeft,
        Left,
        Inside
    };

    struct DragDelta
    {
        QPointF translate;
        qreal scaleX = 1.0;
        qreal scaleY = 1.0;
        qreal angleDelta = 0.0;
        QPointF anchor;
    };

    explicit Annotation_SelectionBox();

    void setBounds(const QRectF &pageBounds);
    QRectF bounds() const;

    Mode mode() const;
    void setMode(Mode m);
    void cycleScaleRotateMode();
    void toggleCornerMode();

    Handle hitTest(const QPointF &pagePos, qreal tolerance) const;

    void beginDrag(Handle h, const QPointF &pagePos);
    void updateDrag(const QPointF &pagePos);
    void endDrag();
    void cancelDrag();
    bool isDragging() const;
    Handle activeHandle() const;

    DragDelta lastDelta() const;

    void paint(QPainter &painter,
               const std::function<QPointF(const QPointF &)> &mapPageToViewport,
               qreal handleSize = 8.0) const;

private:
    QPointF handlePos(Handle h) const;
    DragDelta computeDelta(const QPointF &pagePos) const;

    QRectF m_bounds;
    QRectF m_startBounds;   // beginDrag 时冻结,computeDelta 用
    Mode m_mode = Mode::Scale;
    Handle m_activeHandle = Handle::None;
    QPointF m_startPos;
    QPointF m_currentPos;
    bool m_dragging = false;
    DragDelta m_lastDelta;
};

#endif // ANNOTATION_SELECTION_BOX_H
