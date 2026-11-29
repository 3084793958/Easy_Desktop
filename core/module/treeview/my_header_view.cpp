#include "my_header_view.h"

#include <QPainter>
#include <QPainterPath>
#include <QFontMetrics>

My_Header_View::My_Header_View(Qt::Orientation orientation,
                               QWidget *parent,
                               QColor *header_color,
                               QColor *header_bg_color,
                               QColor *first_color,
                               QColor *second_color,
                               QColor *select_color,
                               QColor *hover_color,
                               QColor *alternate_background_color,
                               int *radius)
    : QHeaderView(orientation, parent)
    , m_header_color(header_color)
    , m_header_bg_color(header_bg_color)
    , m_first_color(first_color)
    , m_second_color(second_color)
    , m_select_color(select_color)
    , m_hover_color(hover_color)
    , m_alternate_background_color(alternate_background_color)
    , m_radius(radius)
{
    setSectionsClickable(true);
    setHighlightSections(false);
    setStretchLastSection(false);
    setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    setAttribute(Qt::WA_StyledBackground, false);
    setAutoFillBackground(false);
}

void My_Header_View::paintSection(QPainter *painter, const QRect &rect, int logicalIndex) const
{
    if (painter == nullptr)
    {
        return;
    }
    if (!rect.isValid())
    {
        return;
    }

    painter->save();
    // 去除抗锯齿, 让 1 像素的分隔线更加清晰, 类似系统默认效果
    painter->setRenderHint(QPainter::Antialiasing, false);

    // 1. 填充背景
    QColor bg(230, 230, 230);
    if (m_header_bg_color != nullptr)
    {
        bg = *m_header_bg_color;
    }
    painter->fillRect(rect, bg);

    // 2. 计算边框颜色 (稍微比背景深一点)
    QColor borderColor = bg.darker(115);

    // 3. 绘制竖直分隔线 (非最后一列)
    if (logicalIndex != count() - 1)
    {
        painter->setPen(QPen(borderColor, 1, Qt::SolidLine));
        painter->drawLine(rect.topRight(), rect.bottomRight());
    }

    // 4. 绘制底边线
    painter->setPen(QPen(borderColor, 1, Qt::SolidLine));
    painter->drawLine(rect.bottomLeft(), rect.bottomRight());

    // 5. 绘制文字
    QColor textColor(0, 0, 0);
    if (m_header_color != nullptr)
    {
        textColor = *m_header_color;
    }
    painter->setPen(textColor);
    painter->setFont(font());

    QRect textRect = rect;
    int padding = 6;
    textRect.setLeft(rect.left() + padding);

    bool hasSort = (sortIndicatorSection() == logicalIndex && isSortIndicatorShown());
    if (hasSort)
    {
        textRect.setRight(rect.right() - 20);
    }
    else
    {
        textRect.setRight(rect.right() - padding);
    }

    // 文字过长时显示省略号
    QFontMetrics fm(font());
    QString text = model() ? model()->headerData(logicalIndex, orientation(), Qt::DisplayRole).toString() : QString();
    text = fm.elidedText(text, Qt::ElideRight, textRect.width());

    painter->drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter, text);

    // 6. 绘制排序指示器
    if (hasSort)
    {
        int arrowWidth = 12;
        QRect arrowRect(rect.right() - arrowWidth - 4,
                        rect.center().y() - arrowWidth / 2,
                        arrowWidth,
                        arrowWidth);
        drawSortIndicator(painter, arrowRect, logicalIndex);
    }

    painter->restore();
}

QSize My_Header_View::sizeHint() const
{
    QFontMetrics fm(font());
    return QSize(QHeaderView::sizeHint().width(), fm.height() + 8);
}
QSize My_Header_View::sectionSizeFromContents(int logicalIndex) const
{
    QSize base = QHeaderView::sectionSizeFromContents(logicalIndex);
    QFontMetrics fm(font());
    return QSize(base.width(), qMax(base.height(), fm.height() + 8));
}

void My_Header_View::drawSortIndicator(QPainter *painter, const QRect &rect, int logicalIndex) const
{
    if (painter == nullptr)
    {
        return;
    }
    (void) logicalIndex;
    QColor color(0, 0, 0, 255);
    if (m_header_color != nullptr)
    {
        color = *m_header_color;
    }
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    QPen pen(color, 1.5);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    painter->setPen(pen);
    painter->setBrush(Qt::NoBrush);

    QPointF c = QRectF(rect).center();
    qreal w = rect.width() * 0.35;
    qreal h = rect.height() * 0.2;
    Qt::SortOrder order = sortIndicatorOrder();
    
    if (orientation() == Qt::Horizontal)
    {
        if (order == Qt::AscendingOrder)
        {
            // 向上 120度 折线 ^
            painter->drawLine(QPointF(c.x() - w, c.y() + h), QPointF(c.x(), c.y() - h));
            painter->drawLine(QPointF(c.x(), c.y() - h), QPointF(c.x() + w, c.y() + h));
        }
        else
        {
            // 向下 120度 折线 v
            painter->drawLine(QPointF(c.x() - w, c.y() - h), QPointF(c.x(), c.y() + h));
            painter->drawLine(QPointF(c.x(), c.y() + h), QPointF(c.x() + w, c.y() - h));
        }
    }
    else
    {
        if (order == Qt::AscendingOrder)
        {
            // 向左 120度 折线 <
            painter->drawLine(QPointF(c.x() + h, c.y() - w), QPointF(c.x() - h, c.y()));
            painter->drawLine(QPointF(c.x() - h, c.y()), QPointF(c.x() + h, c.y() + w));
        }
        else
        {
            // 向右 120度 折线 >
            painter->drawLine(QPointF(c.x() - h, c.y() - w), QPointF(c.x() + h, c.y()));
            painter->drawLine(QPointF(c.x() + h, c.y()), QPointF(c.x() - h, c.y() + w));
        }
    }
    painter->restore();
}
