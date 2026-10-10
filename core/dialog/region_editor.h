#ifndef REGION_EDITOR_H
#define REGION_EDITOR_H

#include <QDialog>
#include <QWidget>
#include <QVector>
#include <QSize>
#include <QPoint>
#include <QRect>

#include "core/libraryload/compile_header/x11_internal_types.h"

class Region_Canvas : public QWidget
{
    Q_OBJECT
public:
    explicit Region_Canvas(QWidget *parent = nullptr);
    void setTargetSize(QSize size);
    QSize targetSize() const;
    void setRects(const QVector<XRectangle> &rects);
    QVector<XRectangle> rects() const;
    void clearRects();
protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
private:
    // 拖拽模式
    enum DragMode
    {
        Drag_None = 0,
        Drag_Drawing = 1,
        Drag_Moving = 2,
        Drag_Resizing = 3
    };

    QRect calcDisplayRect() const;
    QPoint widgetToTarget(const QPoint &p) const;
    QRect targetRectToWidget(const XRectangle &r) const;

    // 命中测试: 返回矩形索引, -1 表示未命中; 若命中手柄, outHandle 返回 0..7
    int hitTest(const QPoint &widgetPos, int *outHandle = nullptr) const;
    int hitTestHandle(const QRect &widgetRect, const QPoint &pos) const;

    // 应用调整大小
    void applyResize(const QPoint &targetPos);
    // 根据鼠标位置刷新光标
    void updateCursorForPos(const QPoint &pos);
    // 将目标坐标矩形写入 m_rects[m_activeIndex]
    void commitActiveRect(int x1, int y1, int x2, int y2);

    QSize m_targetSize;
    QVector<XRectangle> m_rects;

    int m_mode = Drag_None;
    int m_activeIndex = -1;         // 正在编辑的矩形索引
    int m_activeHandle = -1;        // 0..7, -1 表示移动

    QPoint m_dragStart;             // 绘制模式: widget 坐标
    QPoint m_dragEnd;               // 绘制模式: widget 坐标
    QPoint m_moveOffset;            // 移动模式: 鼠标相对矩形左上角的目标坐标偏移
    QRect m_originalTargetRect;     // 调整大小模式: 原始目标坐标矩形

    bool m_ctrlPressed = false;     // 用于绘制手柄
};

class Region_Editor_Dialog : public QDialog
{
    Q_OBJECT
public:
    explicit Region_Editor_Dialog(QWidget *parent, QSize targetSize,
                                  const QVector<XRectangle> &initRects = QVector<XRectangle>());
    QVector<XRectangle> rects() const;
private:
    void initUI();
    Region_Canvas *m_canvas = nullptr;
};

#endif // REGION_EDITOR_H
