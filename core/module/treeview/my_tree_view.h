#ifndef MY_TREE_VIEW_H
#define MY_TREE_VIEW_H

#include <QTreeView>
#include <QSettings>

class QFileSystemModel;
class My_ProxyModel;

class My_Tree_View : public QTreeView
{
    Q_OBJECT
public:
    explicit My_Tree_View(QWidget *parent, QString *m_root_path_ptr);
    ~My_Tree_View() override;
    QFileSystemModel *F_model = nullptr;
    My_ProxyModel *proxyModel = nullptr;
    void updateViewportForStatusBar(int bottom);
    void backToPath();
    static bool yIntersects(const QRect &r1, const QRect &r2);
protected:
    void dropEvent(QDropEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragLeaveEvent(QDragLeaveEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void enterEvent(QEvent *event) override;
private:
    QRubberBand *m_rubberBand = new QRubberBand(QRubberBand::Rectangle, this);
    QPoint origin_pos = QPoint();
    bool setup_rubber = false;
    QString *root_path_ptr = nullptr;
};

#endif // MY_TREE_VIEW_H
