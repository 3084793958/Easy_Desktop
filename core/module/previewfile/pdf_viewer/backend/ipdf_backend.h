#ifndef IPDF_BACKEND_H
#define IPDF_BACKEND_H

#include <QObject>
#include <QWidget>
#include <QSizeF>
#include <QPointF>
#include <QRectF>

class QPainter;

class IPdf_Backend : public QObject
{
    Q_OBJECT
public:
    explicit IPdf_Backend(QObject *parent = nullptr);
    virtual ~IPdf_Backend();

    virtual QWidget *viewport() const = 0;
    virtual int getRenderIndex() const = 0;

    // 加载与清除
    virtual bool load(const QString &filePath) = 0;
    virtual void clear() = 0;

    // 页面信息
    virtual int pageCount() const = 0;
    virtual QSizeF pageSize(int page) const = 0;

    // 当前页
    virtual int currentPage() const = 0;
    virtual void setCurrentPage(int page) = 0;

    // 显示控件(用于嵌入到主界面)
    virtual QWidget *widget() = 0;

    // 缩放
    virtual void setZoomFactor(qreal factor) = 0;
    virtual qreal zoomFactor() const = 0;
    virtual void resetZoom() = 0;
    virtual void setZoomFactorAt(qreal factor, const QPoint &viewportPos) = 0;

    // 视图旋转(数学极坐标方向:逆时针为正,单位:度)
    virtual void setViewRotation(qreal degree) = 0;
    virtual qreal viewRotation() const = 0;

    // 页面排布:0=全横排, 1=单页, 2=双页, n>2=n 页
    virtual void setPagesPerRow(int n) = 0;
    virtual int pagesPerRow() const = 0;

    // 旋转拖动时降采样
    virtual void setLowQualityMode(bool lowQuality) = 0;
    virtual bool lowQualityMode() const = 0;

    // 坐标映射
    virtual QPointF mapPagePointToViewport(int page, const QPointF &pagePt) const = 0;
    virtual QRectF mapPageRectToViewport(int page, const QRectF &pageRect) const = 0;
    virtual bool mapViewportToPage(const QPoint &pos, int *page, QPointF *pagePos) const = 0;

    // 渲染页面
    virtual void paintPage(QPainter *painter, int page, qreal zoom, const QRectF &visiblePageRect = QRectF()) = 0;

signals:
    void currentPageChanged();
};

#endif // IPDF_BACKEND_H
