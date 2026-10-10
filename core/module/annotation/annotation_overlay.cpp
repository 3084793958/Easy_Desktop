#include "annotation_overlay.h"
#include <QPainter>

Annotation_Overlay::Annotation_Overlay(QWidget *parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAttribute(Qt::WA_NoSystemBackground);
    setStyleSheet("background: transparent;");
}
void Annotation_Overlay::setDrawFunction(const std::function<void(QPainter &)> &func)
{
    m_drawFunc = func;
    update();
}
void Annotation_Overlay::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    if (m_drawFunc)
    {
        m_drawFunc(painter);
    }
}
