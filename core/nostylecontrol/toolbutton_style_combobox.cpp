#include "toolbutton_style_combobox.h"
#include <QPainter>
#include <QApplication>

ToolButton_Style_ComboBox::ToolButton_Style_ComboBox(QWidget *parent)
    :No_Style_ComboBox(parent)
{}
void ToolButton_Style_ComboBox::set_Style(int m_radius, QColor m_color, QColor m_hover_color, QColor m_pressed_color, QColor m_text_color, QColor m_disabled_text_color)
{
    radius              = m_radius              ;
    color               = m_color               ;
    hover_color         = m_hover_color         ;
    pressed_color       = m_pressed_color       ;
    text_color          = m_text_color          ;
    disabled_text_color = m_disabled_text_color ;
    update();
}
void ToolButton_Style_ComboBox::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    QStyleOptionComboBox opt;
    initStyleOption(&opt);


    QBrush bgBrush;
    if (opt.state & QStyle::State_MouseOver)
    {
        bgBrush = QBrush(hover_color);
    }
    else
    {
        bgBrush = m_pressed ? QBrush(pressed_color) : QBrush(color);
    }

    painter.setRenderHints(QPainter::RenderHint::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(bgBrush);
    painter.drawRoundedRect(rect(), radius, radius);

    QRect arrowRect = style()->subControlRect(QStyle::CC_ComboBox, &opt, QStyle::SC_ComboBoxArrow, this);
    int arrowSize = 8;
    if (!arrowRect.isEmpty())
    {
        arrowSize = qRound(arrowRect.height() * 0.45);
        if (arrowSize < 8) arrowSize = 8;//限制极小值
        QRect m_arrowRect(arrowRect.right() - arrowSize - 4, arrowRect.top() + (arrowRect.height() - arrowSize) / 2, arrowSize, arrowSize);
        QStyleOption arrowOpt;
        arrowOpt.rect = m_arrowRect;
        arrowOpt.state = opt.state;
        QPalette pal = palette();
        if (isEnabled())
        {
            pal.setColor(QPalette::ButtonText, m_pressed ? qApp->palette().color(QPalette::Highlight) : text_color);
        }
        else
        {
            pal.setColor(QPalette::ButtonText, disabled_text_color);
        }

        arrowOpt.palette = pal;
        style()->drawPrimitive(QStyle::PE_IndicatorArrowDown, &arrowOpt, &painter, this);
    }

    if (!isEditable())
    {
        QRect textRect = rect().adjusted(4, 2, -arrowSize, -2);
        QString text = currentText();
        QPalette pal = palette();
        if (isEnabled())
        {
            pal.setColor(QPalette::Text, m_pressed ? qApp->palette().color(QPalette::Highlight) : text_color);
        }
        else
        {
            pal.setColor(QPalette::Text, disabled_text_color);
        }
        style()->drawItemText(&painter, textRect, Qt::AlignCenter | Qt::AlignVCenter, pal, isEnabled(), text, QPalette::Text);
    }
}
