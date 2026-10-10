#ifndef MY_TABLE_VIEW_H
#define MY_TABLE_VIEW_H

#include <QListView>
#include <QSettings>

class QFileSystemModel;
class My_ProxyModel;

class My_Table_View : public QListView
{
    Q_OBJECT
public:
    explicit My_Table_View(QWidget *parent, QString *m_root_path_ptr);
    ~My_Table_View() override;
    QFileSystemModel *F_model = nullptr;
    My_ProxyModel *proxyModel = nullptr;
    void updateViewportForStatusBar(int bottom);
    void backToPath();
protected:
    void dropEvent(QDropEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragLeaveEvent(QDragLeaveEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void enterEvent(QEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
private:
    QRubberBand *m_rubberBand = new QRubberBand(QRubberBand::Rectangle, this);
    QPoint origin_pos = QPoint();
    bool setup_rubber = false;
    QString *root_path_ptr = nullptr;
};

#endif // MY_TABLE_VIEW_H
