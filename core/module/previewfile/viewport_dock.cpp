#include "viewport_dock.h"

ViewportDock::ViewportDock(QWidget *viewport, QObject *parent)
    : QObject(parent)
    , m_viewport(viewport)
{}
ViewportDock::~ViewportDock()
{}
void ViewportDock::addToViewPort(QWidget *w, Edge edge)
{
    if (w == nullptr)
    {
        return;
    }
    if (m_edges.contains(w))
    {
        setDockEdge(w, edge);
        return;
    }
    m_edges.insert(w, edge);
    m_ordered.append(w);
    if (m_viewport != nullptr && w->parentWidget() != m_viewport)
    {
        w->setParent(m_viewport);
    }
    w->show();
    w->raise();
    layoutAll();
}
void ViewportDock::removeFromViewPort(QWidget *w)
{
    if (w == nullptr || !m_edges.contains(w))
    {
        return;
    }
    m_edges.remove(w);
    m_ordered.removeAll(w);
    if (m_viewport != nullptr && w->parentWidget() == m_viewport)
    {
        w->hide();
        w->setParent(nullptr);
    }
    layoutAll();
}
void ViewportDock::setDockEdge(QWidget *w, Edge edge)
{
    if (w == nullptr || !m_edges.contains(w))
    {
        return;
    }
    m_edges[w] = edge;
    layoutAll();
}
ViewportDock::Edge ViewportDock::dockEdge(QWidget *w) const
{
    return m_edges.value(w, Edge::Top);
}
bool ViewportDock::contains(QWidget *w) const
{
    return m_edges.contains(w);
}
QWidget *ViewportDock::viewport() const
{
    return m_viewport;
}
void ViewportDock::layoutAll()
{
    if (m_viewport == nullptr)
    {
        return;
    }
    const int vpW = m_viewport->width();
    const int vpH = m_viewport->height();
    if (vpW <= 0 || vpH <= 0)
    {
        return;
    }

    // 取 widget 的有效首选尺寸:sizeHint 会被 clamp 到 [min, max]
    auto effectiveSize = [](QWidget *w) -> QSize
    {
        QSize s = w->sizeHint();
        s.setWidth(qBound(w->minimumWidth(), s.width(), w->maximumWidth()));
        s.setHeight(qBound(w->minimumHeight(), s.height(), w->maximumHeight()));
        if (s.width() < 1)
        {
            s.setWidth(1);
        }
        if (s.height() < 1)
        {
            s.setHeight(1);
        }
        return s;
    };

    // 第一遍:累计各边的总厚度
    int topH = 0;
    int bottomH = 0;
    int leftW = 0;
    int rightW = 0;
    for (QWidget *w : m_ordered)
    {
        if (w == nullptr || !m_edges.contains(w) || !w->isVisible())
        {
            continue;
        }
        const Edge e = m_edges.value(w);
        const QSize eff = effectiveSize(w);
        if (e == Edge::Top)
        {
            topH += eff.height();
        }
        else if (e == Edge::Bottom)
        {
            bottomH += eff.height();
        }
        else if (e == Edge::Left)
        {
            leftW += eff.width();
        }
        else if (e == Edge::Right)
        {
            rightW += eff.width();
        }
    }

    // 第二遍:按边逐一放置
    int topOffset = 0;
    for (QWidget *w : m_ordered)
    {
        if (w == nullptr || !m_edges.contains(w) || !w->isVisible())
        {
            continue;
        }
        if (m_edges.value(w) != Edge::Top)
        {
            continue;
        }
        const int wh = effectiveSize(w).height();
        w->setGeometry(0, topOffset, vpW, wh);
        topOffset += wh;
    }

    int bottomOffset = 0;
    for (QWidget *w : m_ordered)
    {
        if (w == nullptr || !m_edges.contains(w) || !w->isVisible())
        {
            continue;
        }
        if (m_edges.value(w) != Edge::Bottom)
        {
            continue;
        }
        const int wh = effectiveSize(w).height();
        w->setGeometry(0, vpH - bottomOffset - wh, vpW, wh);
        bottomOffset += wh;
    }

    const int midTop = topOffset;
    const int midH = vpH - topOffset - bottomOffset;

    int leftOffset = 0;
    for (QWidget *w : m_ordered)
    {
        if (w == nullptr || !m_edges.contains(w) || !w->isVisible())
        {
            continue;
        }
        if (m_edges.value(w) != Edge::Left)
        {
            continue;
        }
        const int ww = effectiveSize(w).width();
        w->setGeometry(leftOffset, midTop, ww, midH);
        leftOffset += ww;
    }

    int rightOffset = 0;
    for (QWidget *w : m_ordered)
    {
        if (w == nullptr || !m_edges.contains(w) || !w->isVisible())
        {
            continue;
        }
        if (m_edges.value(w) != Edge::Right)
        {
            continue;
        }
        const int ww = effectiveSize(w).width();
        w->setGeometry(vpW - rightOffset - ww, midTop, ww, midH);
        rightOffset += ww;
    }

    m_viewport->setContentsMargins(leftOffset, topOffset, rightOffset, bottomOffset);
}
