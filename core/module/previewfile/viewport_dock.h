#ifndef VIEWPORT_DOCK_H
#define VIEWPORT_DOCK_H

#include <QObject>
#include <QWidget>
#include <QHash>
#include <QList>

class ViewportDock : public QObject
{
    Q_OBJECT
public:
    enum class Edge
    {
        Top,
        Bottom,
        Left,
        Right
    };

    explicit ViewportDock(QWidget *viewport, QObject *parent = nullptr);
    ~ViewportDock() override;

    void addToViewPort(QWidget *w, Edge edge);
    void removeFromViewPort(QWidget *w);
    void setDockEdge(QWidget *w, Edge edge);
    Edge dockEdge(QWidget *w) const;
    bool contains(QWidget *w) const;
    QWidget *viewport() const;

    void layoutAll();

private:
    QWidget *m_viewport = nullptr;
    QHash<QWidget *, Edge> m_edges;
    QList<QWidget *> m_ordered;
};

#endif // VIEWPORT_DOCK_H
