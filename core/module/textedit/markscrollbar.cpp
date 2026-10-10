#include "markscrollbar.h"

#include <QPainter>
#include <QStyle>
#include <QStyleOptionSlider>

MarkScrollBar::MarkScrollBar(QTextDocument *doc, QColor *color, QSet<int> *initialLines, QWidget *parent)
    : QScrollBar(parent),
      m_document(doc),
      m_markColor(color),
      m_markedLines(initialLines)
{
    setOrientation(Qt::Vertical);
}
void MarkScrollBar::paintEvent(QPaintEvent *event)
{
    QScrollBar::paintEvent(event);

    if (!m_markedLines || m_markedLines->isEmpty() || !m_document || !m_markColor)
    {
        return;
    }

    int totalLines = m_document->blockCount();
    if (totalLines == 0)
    {
        return;
    }


    QStyleOptionSlider opt;
    initStyleOption(&opt);
    QRect grooveRect = style()->subControlRect(QStyle::CC_ScrollBar, &opt, QStyle::SC_ScrollBarGroove, this);
    if (grooveRect.isNull())
    {
        grooveRect = rect().adjusted(2, 2, -2, -2);
    }

    int grooveHeight = grooveRect.height();
    int maxLineWidth = qMax(1, grooveHeight >> 6);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(QPen(*m_markColor, maxLineWidth));


    int lineLength = 10;
    int centerX = grooveRect.center().x();

    QVector<int> remove_vec;
    for (int line : *m_markedLines)
    {
        if (line < 0 || line >= totalLines)
        {
            remove_vec << line;
            continue;
        }
        double ratio = static_cast<double>(line) / totalLines;
        int y = grooveRect.top() + static_cast<int>(ratio * grooveRect.height());
        y = qBound(grooveRect.top() + 1, y, grooveRect.bottom() - 1);

        painter.drawLine(centerX - lineLength/2, y, centerX + lineLength/2, y);
    }
    for (int i = 0; i < remove_vec.count(); ++i)
    {
        m_markedLines->remove(remove_vec.at(i));
    }
}
