#include "visual_chart.h"
#include <QtMath>

Visual_Chart::Visual_Chart(QObject *parent, int m_x_num, int m_y_num,
                           QColor m_gird_color, QColor m_text_color, QColor m_focus_color,
                           short m_legend_pos, int m_legend_style)
    :QObject(parent)
    ,x_num(m_x_num)
    ,y_num(m_y_num)
    ,gird_color(m_gird_color)
    ,text_color(m_text_color)
    ,focus_color(m_focus_color)
    ,legend_pos(m_legend_pos)
    ,legend_style(m_legend_style)
{}
Visual_Chart::~Visual_Chart()
{}
void Visual_Chart::addSeries(Visual_QLineSeries *series)
{
    if (!m_series.contains(series))
    {
        m_series.append(series);
        series->setChart(this);
    }
}
void Visual_Chart::removeSeries(Visual_QLineSeries *series)
{
    if (m_series.removeOne(series))
    {
        series->setChart(nullptr);
        if (m_focusSeries == series)
        {
            m_focusSeries = nullptr;
        }
    }
}
void Visual_Chart::clearSeries()
{
    m_series.clear();
    m_focusSeries = nullptr;
}
void Visual_Chart::addAxis(Visual_ValueAxis *axis, Qt::Alignment alignment)
{
    if (alignment == Qt::AlignBottom || alignment == Qt::AlignTop)
    {
        m_axisX = axis;
    }
    else if (alignment == Qt::AlignLeft || alignment == Qt::AlignRight)
    {
        m_axisY = axis;
    }
}
void Visual_Chart::removeAxis(Visual_ValueAxis *axis)
{
    if (m_axisX == axis)
    {
        m_axisX = nullptr;
    }
    if (m_axisY == axis)
    {
        m_axisY = nullptr;
    }
}
void Visual_Chart::setFocusSeries(Visual_QLineSeries *series)
{
    if (m_focusSeries == series)
    {
        return;
    }
    m_focusSeries = series;
}
bool Visual_Chart::hitTest(const QPoint &pos, int &seriesIndex) const
{
    for (int i = 0; i < m_legendRects.size(); ++i)
    {
        if (m_legendRects.at(i).contains(pos))
        {
            seriesIndex = i;
            return true;
        }
    }
    return false;
}
Visual_QLineSeries *Visual_Chart::focusSeries() const
{
    return m_focusSeries;
}
Visual_QLineSeries *Visual_Chart::seriesAt(int index) const
{
    if (index < 0 || index >= m_series.count())
    {
        return nullptr;
    }
    for (int i = 0; i < m_series.count(); ++i)
    {
        if (!m_series[i]->isVisible())
        {
            ++index;
        }
        if (index == i)
        {
            return m_series.at(i);
        }
    }
    return nullptr;
}
Visual_Chart *Visual_Chart::chart() const
{
    return const_cast<Visual_Chart *>(this);
}
void Visual_Chart::paint(QPainter *painter, const QRect &rect)
{
    if (!painter)
    {
        return;
    }
    painter->setRenderHint(QPainter::Antialiasing);

    painter->fillRect(rect, Qt::transparent);

    if (m_series.isEmpty() || !m_axisX || !m_axisY)
    {
        return;
    }

    painter->setFont(m_axisX->labelsFont());

    QFontMetrics fm(painter->font());

    int charWidth = fm.averageCharWidth();
    int charHeight = fm.height();

    double yMin = m_axisY->min(), yMax = m_axisY->max();
    double yRange = yMax - yMin;
    if (qFuzzyIsNull(yRange))
    {
        return;
    }
    int maxYLabelWidth = 0;
    int yTickCount = qMax(2, y_num);
    for (int i = 0; i <= yTickCount; ++i)
    {
        double y = yMin + i * (yRange / yTickCount);
        QString label = QString::number(y, 'f', 1);//一位小数
        int w = fm.horizontalAdvance(label);
        if (w > maxYLabelWidth)
        {
            maxYLabelWidth = w;
        }
    }
    int leftMargin = maxYLabelWidth + charWidth * 2;

    double xMin = m_axisX->min(), xMax = m_axisX->max();
    double xRange = xMax - xMin;
    if (qFuzzyIsNull(xRange)) return;
    int xTickCount = qMax(2, x_num);
    int maxXLabelWidth = 0;
    for (int i = 0; i <= xTickCount; ++i)
    {
        double x = xMin + i * (xRange / xTickCount);
        QString label = QString::number(x, 'f', 1);
        int w = fm.horizontalAdvance(label);
        if (w > maxXLabelWidth)
        {
            maxXLabelWidth = w;
        }
    }
    int bottomMargin = charHeight + charWidth * 2;
    int extraRightMargin = maxXLabelWidth / 2 + charWidth * 2;

    //图例size
    int legendWidth = 0, legendHeight = 0;
    int itemHeight = fm.height() + 6;
    int itemWidth = fm.height();
    int spacing = 5;
    int textOffset = itemWidth + 10;

    bool isHorizontal = (legend_pos == 0 || legend_pos == 1);

    if (isHorizontal)
    {
        int totalWidth = 0;
        int maxItemHeight = itemHeight;
        for (Visual_QLineSeries *series : m_series)
        {
            if (!series->isVisible())
            {
                continue;
            }
            QString name = series->name();
            if (name.isEmpty())
            {
                name = " ";
            }
            int textWidth = fm.horizontalAdvance(name);
            int itemTotalWidth = textOffset + textWidth + 10;
            totalWidth += itemTotalWidth + spacing;
        }
        if (!m_series.isEmpty())
        {
            totalWidth -= spacing;
        }
        legendWidth = totalWidth;
        legendHeight = maxItemHeight;
    }
    else
    {
        int maxWidth = 0;
        int totalHeight = 0;
        for (Visual_QLineSeries *series : m_series)
        {
            if (!series->isVisible())
            {
                continue;
            }
            QString name = series->name();
            if (name.isEmpty())
            {
                name = " ";
            }
            int textWidth = fm.horizontalAdvance(name);
            int itemTotalWidth = textOffset + textWidth + 10;
            if (itemTotalWidth > maxWidth)
            {
                maxWidth = itemTotalWidth;
            }
            totalHeight += itemHeight + spacing;
        }
        if (!m_series.isEmpty())
        {
            totalHeight -= spacing;
        }
        legendWidth = maxWidth;
        legendHeight = totalHeight;
    }

    m_legendWidth = legendWidth;
    m_legendHeight = legendHeight;

    int topMargin = static_cast<int>(charHeight * 0.5);
    int rightMargin = qMax(extraRightMargin, 0);
    if (legend_pos == 3)//右
    {
        rightMargin = qMax(rightMargin, legendWidth + charWidth * 2);
    }
    else if (legend_pos == 2)//左
    {
        leftMargin += legendWidth + charWidth * 2;
    }
    else if (legend_pos == 0)//上
    {
        topMargin = legendHeight + itemHeight + charWidth;
    }
    else if (legend_pos == 1)//下
    {
        bottomMargin += legendHeight + charWidth;
    }

    QRect chartRect = rect.adjusted(leftMargin, topMargin, -rightMargin, -bottomMargin);
    if (chartRect.width() <= 0 || chartRect.height() <= 0)
    {
        return;
    }

    drawAxesAndGrid(painter, chartRect);
    drawSeries(painter, chartRect);
    drawLegend(painter, chartRect);
}
void Visual_Chart::drawLegend(QPainter *painter, const QRect &chartRect)
{
    QFontMetrics fm(painter->font());
    int charWidth = fm.averageCharWidth();
    int charHeight = fm.height();
    int itemHeight = charHeight + 6;
    int itemWidth = charHeight;
    int spacing = charWidth >> 1;
    int textOffset = itemWidth + charWidth;

    m_legendRects.clear();

    bool isHorizontal = (legend_pos == 0 || legend_pos == 1);

    int legendWidth = 0, legendHeight = 0;
    if (isHorizontal)
    {
        int totalWidth = 0;
        for (Visual_QLineSeries *series : m_series)
        {
            if (!series->isVisible())
            {
                continue;
            }
            QString name = series->name();
            if (name.isEmpty())
            {
                name = " ";
            }
            int textWidth = fm.horizontalAdvance(name);
            int itemTotalWidth = textOffset + textWidth + 10;
            totalWidth += itemTotalWidth + spacing;
        }
        if (!m_series.isEmpty())
        {
            totalWidth -= spacing;
        }
        legendWidth = totalWidth;
        legendHeight = itemHeight;
    }
    else
    {
        int maxWidth = 0;
        int totalHeight = 0;
        for (Visual_QLineSeries *series : m_series)
        {
            if (!series->isVisible())
            {
                continue;
            }
            QString name = series->name();
            if (name.isEmpty())
            {
                name = " ";
            }
            int textWidth = fm.horizontalAdvance(name);
            int itemTotalWidth = textOffset + textWidth + 10;
            if (itemTotalWidth > maxWidth)
            {
                maxWidth = itemTotalWidth;
            }
            totalHeight += itemHeight + spacing;
        }
        if (!m_series.isEmpty())
        {
            totalHeight -= spacing;
        }
        legendWidth = maxWidth;
        legendHeight = totalHeight;
    }



    int legendX = 0, legendY = 0;
    switch (legend_pos)
    {
    case 0:
    {
        legendX = chartRect.left() + (chartRect.width() - legendWidth) / 2;
        legendY = chartRect.top() - legendHeight - charWidth;
        break;
    }
    case 1:
    {
        legendX = chartRect.left() + (chartRect.width() - legendWidth) / 2;
        legendY = chartRect.bottom() + charWidth * 2;
        break;
    }
    case 2:
    {
        legendX = charWidth * 2;
        legendY = chartRect.top() + charWidth;
        break;
    }
    case 3:
    default:
    {
        legendX = chartRect.right() + charWidth;
        legendY = chartRect.top() + charWidth;
        break;
    }
    }

    QFont font_old = painter->font();
    if (isHorizontal)
    {
        int xPos = legendX;
        for (int i = 0; i < m_series.size(); ++i)
        {
            painter->setFont(font_old);
            Visual_QLineSeries *series = m_series.at(i);
            if (!series->isVisible())
            {
                continue;
            }

            QString name = series->name();
            if (name.isEmpty())
            {
                name = " ";
            }

            bool isFocus = (m_focusSeries == series);


            QRect colorRect;
            if (legend_style == 1)
            {
                colorRect = QRect(xPos + charWidth / 2, legendY, itemWidth, itemHeight - 4);
                painter->setPen(isFocus ? QPen(focus_color, 2) : Qt::NoPen);
                painter->setBrush(series->color());
                painter->drawRect(colorRect);
            }
            else//0
            {
                colorRect = QRect(xPos + charWidth / 2 + 3, legendY + 3, itemHeight - 4 - 6, itemHeight - 4 - 6);
                painter->setPen(QPen(isFocus ? focus_color : Qt::black, isFocus ? 2 : 1));
                painter->setBrush(series->color());
                painter->drawRoundedRect(colorRect, 2, 2);
            }

            painter->setPen(isFocus ? focus_color : text_color);
            QFont font = painter->font();
            font.setBold(font.bold() || isFocus);
            painter->setFont(font);

            QFontMetrics fm2(painter->font());
            int textWidth = fm2.horizontalAdvance(name);

            QRect textRect(xPos + textOffset, legendY, textWidth, itemHeight - 4);
            painter->drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter, name);

            QRect itemRect = colorRect.united(textRect);
            itemRect.adjust(-5, -2, 5, 2);
            m_legendRects.append(itemRect);

            int itemTotalWidth = textOffset + textWidth + 10;
            xPos += itemTotalWidth + spacing;
        }
    }
    else
    {
        int yPos = legendY;
        for (int i = 0; i < m_series.size(); ++i)
        {
            painter->setFont(font_old);
            Visual_QLineSeries *series = m_series.at(i);
            if (!series->isVisible())
            {
                continue;
            }

            QString name = series->name();
            if (name.isEmpty())
            {
                name = " ";
            }
            bool isFocus = (m_focusSeries == series);


            QRect colorRect;
            if (legend_style == 1)
            {
                colorRect = QRect(legendX + charWidth / 2, yPos, itemWidth, itemHeight - 4);
                painter->setPen(isFocus ? QPen(focus_color, 2) : Qt::NoPen);
                painter->setBrush(series->color());
                painter->drawRect(colorRect);
            }
            else//0
            {
                colorRect = QRect(legendX + charWidth / 2 + 3, yPos + 3, itemHeight - 4 - 6, itemHeight - 4 - 6);
                painter->setPen(QPen(isFocus ? focus_color : Qt::black, isFocus ? 2 : 1));
                painter->setBrush(series->color());
                painter->drawRoundedRect(colorRect, 2, 2);
            }

            painter->setPen(isFocus ? focus_color : text_color);
            QFont font = painter->font();
            font.setBold(font.bold() || isFocus);
            painter->setFont(font);

            QFontMetrics fm2(painter->font());
            int textWidth = fm2.horizontalAdvance(name);

            QRect textRect(legendX + textOffset, yPos, textWidth, itemHeight - 4);
            painter->drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter, name);

            QRect itemRect = colorRect.united(textRect);
            itemRect.adjust(-5, -2, 5, 2);
            m_legendRects.append(itemRect);

            yPos += itemHeight + spacing;
        }
    }
}
void Visual_Chart::drawAxesAndGrid(QPainter *painter, const QRect &chartRect)
{
    double xMin = m_axisX->min(), xMax = m_axisX->max();
    double yMin = m_axisY->min(), yMax = m_axisY->max();
    double xRange = xMax - xMin;
    double yRange = yMax - yMin;
    if (qFuzzyIsNull(xRange) || qFuzzyIsNull(yRange))
    {
        return;
    }

    int left = chartRect.left(), right = chartRect.right();
    int top = chartRect.top(), bottom = chartRect.bottom();
    int width = chartRect.width(), height = chartRect.height();

    auto xToPixel = [&](double x) -> int
    {
        return left + static_cast<int>((x - xMin) / xRange * width);
    };
    auto yToPixel = [&](double y) -> int
    {
        return bottom - static_cast<int>((y - yMin) / yRange * height);
    };

    QPen gridPen(gird_color);
    gridPen.setStyle(Qt::DashLine);
    painter->setPen(gridPen);
    painter->setFont(m_axisX->labelsFont());

    int yTickCount = qMax(2, y_num);
    int xTickCount = qMax(2, x_num);

    QFontMetrics fm(painter->font());
    int charWidth = fm.averageCharWidth();
    int charHeight = fm.height();
    //Y
    for (int i = 0; i <= yTickCount; ++i)
    {
        double y = yMin + i * (yRange / yTickCount);
        int yPos = yToPixel(y);
        painter->setPen(gird_color);
        painter->drawLine(left, yPos, right, yPos);

        painter->setPen(text_color);
        QString label = QString::number(y, 'f', 1);

        int labelHeight = charHeight;
        QRect labelRect;
        if (legend_pos == 2)
        {
            int leftOffset = m_legendWidth + charWidth;
            labelRect = QRect(leftOffset, yPos - labelHeight / 2, chartRect.left() - 5 - leftOffset, labelHeight);
        }
        else
        {
            labelRect = QRect(0, yPos - labelHeight / 2, chartRect.left() - 5, labelHeight);
        }
        painter->drawText(labelRect, Qt::AlignRight | Qt::AlignVCenter, label);
    }

    //X
    for (int i = 0; i <= xTickCount; ++i)
    {
        double x = xMin + i * (xRange / xTickCount);
        int xPos = xToPixel(x);
        painter->setPen(gird_color);
        painter->drawLine(xPos, top, xPos, bottom);

        painter->setPen(text_color);
        QString label = QString::number(x, 'f', 1);

        int labelWidth = fm.horizontalAdvance(label);
        int labelHeight = charHeight;
        int offset = static_cast<int>(charWidth * 0.5);
        QRect labelRect(xPos - labelWidth/2, chartRect.bottom() + offset, labelWidth, labelHeight);
        painter->drawText(labelRect, Qt::AlignHCenter | Qt::AlignTop, label);
    }

    painter->setPen(QPen(gird_color, 1));
    painter->drawRect(chartRect);
}
void Visual_Chart::drawSeries(QPainter *painter, const QRect &chartRect)
{
    double xMin = m_axisX->min(), xMax = m_axisX->max();
    double yMin = m_axisY->min(), yMax = m_axisY->max();
    double xRange = xMax - xMin;
    double yRange = yMax - yMin;
    if (qFuzzyIsNull(xRange) || qFuzzyIsNull(yRange))
    {
        return;
    }

    int left = chartRect.left();
    int bottom = chartRect.bottom();
    int width = chartRect.width(), height = chartRect.height();

    auto xToPixel = [&](double x) -> int
    {
        return left + static_cast<int>((x - xMin) / xRange * width);
    };
    auto yToPixel = [&](double y) -> int
    {
        return bottom - static_cast<int>((y - yMin) / yRange * height);
    };

    for (Visual_QLineSeries *series : m_series)
    {
        if (!series->isVisible())
        {
            continue;
        }

        const auto &points = series->points();
        if (points.size() < 2)
        {
            continue;
        }

        bool isFocus = (m_focusSeries == series);

        QPen pen(isFocus ? focus_color : series->color(), isFocus ? 4 : 2);
        painter->setPen(pen);

        QPointF prev;
        for (int i = 0; i < points.size(); ++i)
        {
            QPointF p = points.at(i);
            QPointF pixelP(xToPixel(p.x()), yToPixel(p.y()));
            if (i > 0)
            {
                painter->drawLine(prev, pixelP);
            }
            prev = pixelP;
        }
    }
}
