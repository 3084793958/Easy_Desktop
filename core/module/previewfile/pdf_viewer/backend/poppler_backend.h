#ifndef POPPLER_BACKEND_H
#define POPPLER_BACKEND_H

#include "ipdf_backend.h"
#include <QAbstractScrollArea>
#include <QCache>
#include <QPair>
#include <QVector>
#include <QImage>
#include <QSet>
#include <QThreadPool>
#include <QPointF>

class Poppler_Loader;
class PopplerViewWidget;

struct Poppler_PageLayout
{
    QPointF topLeft;
    int width = 0;
    int height = 0;
};

class Poppler_Backend : public IPdf_Backend
{
    Q_OBJECT
public:
    explicit Poppler_Backend(QWidget *parent = nullptr);
    ~Poppler_Backend() override;

    bool load(const QString &filePath) override;
    void clear() override;
    int pageCount() const override;
    QSizeF pageSize(int page) const override;
    int currentPage() const override;
    void setCurrentPage(int page) override;
    QWidget *widget() override;
    void setZoomFactor(qreal factor) override;
    void setZoomFactorAt(qreal factor, const QPoint &viewportPos) override;
    qreal zoomFactor() const override;
    void resetZoom() override;
    QWidget *viewport() const override;
    int getRenderIndex() const override;

    void setViewRotation(qreal degree) override;
    qreal viewRotation() const override;
    void setPagesPerRow(int n) override;
    int pagesPerRow() const override;
    void setLowQualityMode(bool lowQuality) override;
    bool lowQualityMode() const override;

    QPointF mapPagePointToViewport(int page, const QPointF &pagePt) const override;
    QRectF mapPageRectToViewport(int page, const QRectF &pageRect) const override;
    bool mapViewportToPage(const QPoint &pos, int *page, QPointF *pagePos) const override;
    void paintPage(QPainter *painter, int page, qreal zoom,
                   const QRectF &visiblePageRect) override;

    void *getPopplerDocument() const;
    QAbstractScrollArea *getPopplerView() const;

    QSizeF estimatedPageSize(int page) const;
    void ensureAllPageSizes();

signals:
    void pageRendered(int page, int zoomMilli);

private:
    QSizeF rawPageSize(int page) const;
    QImage *getCachedPageImage(int page, qreal zoom) const;
    QImage *getOrCreateThumbnail(int page) const;
    QImage renderPageSync(int page, qreal zoom, bool lowQuality);
    void requestPageAsync(int page, qreal zoom);
    void clearPageObjects();
    void *getOrCreatePage(int page) const;

    Poppler_Loader *m_loader = nullptr;

    void *m_document = nullptr;
    qreal m_zoom = 1.0;
    int m_currentPage = 0;
    qreal m_viewRotation = 0.0;
    int m_pagesPerRow = 1;
    bool m_lowQuality = false;

    mutable QVector<QSizeF> m_pageSizes;
    mutable QCache<QPair<int, int>, QImage> m_pageCache;
    mutable QCache<int, QImage> m_thumbCache;

    mutable QHash<int, void *> m_pageObjects;

    QThreadPool *m_renderPool = nullptr;
    QSet<QPair<int, int>> m_pendingRenders;

    friend class PopplerViewWidget;
    PopplerViewWidget *m_widget = nullptr;
};

class PopplerViewWidget : public QAbstractScrollArea
{
    Q_OBJECT
public:
    explicit PopplerViewWidget(Poppler_Backend *backend, QWidget *parent = nullptr);
    void setZoomFactor(qreal zoom);
    void setZoomFactorAt(qreal zoom, const QPoint &anchor);
    qreal zoomFactor() const;
    void setDocument(void *doc);
    void updateScrollBars();
    void rebuildLayout();
    QPointF mapPagePointToViewport(int page, const QPointF &pagePt) const;
    QRectF mapPageRectToViewport(int page, const QRectF &pageRect) const;
    bool mapViewportToPage(const QPoint &pos, int *page, QPointF *pagePos) const;

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

public slots:
    void onScrollBarChanged();
    void onPageRendered(int page, int zoomMilli);

private:
    void updateCurrentPage();
    QPointF mapViewportToDoc(const QPointF &vp) const;
    QSize pagePixelSize(int page, qreal zoom) const;

    Poppler_Backend *m_backend = nullptr;
    void *m_document = nullptr;
    qreal m_zoom = 1.0;

public:
    QVector<Poppler_PageLayout> m_pageLayouts;
private:
    QSizeF m_documentSize;
    QPointF m_centerOffset;
};

#endif // POPPLER_BACKEND_H
