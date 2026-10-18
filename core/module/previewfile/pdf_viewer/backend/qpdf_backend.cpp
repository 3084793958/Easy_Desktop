#include "qpdf_backend.h"
#include "core/libraryload/qpdf_loader.h"

#include <QScrollBar>
#include <QPainter>
#include <QResizeEvent>
#include <QMouseEvent>
#include <QTimer>
#include <QThreadPool>
#include <QFutureWatcher>
#include <QtConcurrent/QtConcurrent>
#include <QImage>
#include <QTransform>
#include <cmath>
#include <limits>

#include "core/nostylecontrol/no_style_scrollbar.h"

namespace
{
    const int   kPreloadPageCount    = 15;
    const qreal kPageSpacing         = 10.0;
    const int   kCacheCostBytes      = 256 * 1024 * 1024;
    const int   kThumbWidth          = 256;
    const int   kThumbCacheCost      = 32;
    const int   kMaxRenderDim        = 8192;                       // 单边像素上限
    const qint64 kMaxRenderPixels    = 32LL * 1024LL * 1024LL;     // 总像素上限
}

QPdf_Backend::QPdf_Backend(QWidget *parent)
    : IPdf_Backend(parent)
{
    m_pageCache.setMaxCost(kCacheCostBytes);
    m_thumbCache.setMaxCost(kThumbCacheCost);

    m_renderPool = new QThreadPool(this);
    m_renderPool->setMaxThreadCount(1);

    m_loader = QPdf_Loader::instance();
    if (!m_loader || !m_loader->isLoaded())
    {
        return;
    }

    m_widget = new QPdfViewWidget(this, parent);
    connect(this, &QPdf_Backend::pageRendered,
            m_widget, &QPdfViewWidget::onPageRendered);
}
QPdf_Backend::~QPdf_Backend()
{
    if (m_renderPool)
    {
        m_renderPool->clear();
        m_renderPool->waitForDone();
    }
    clear();
}
bool QPdf_Backend::load(const QString &filePath)
{
    if (!m_widget || !m_loader || !m_loader->isLoaded())
    {
        return false;
    }

    clear();

    void *doc = m_loader->createDocument(this);
    if (!doc)
    {
        return false;
    }

    if (!m_loader->documentLoad(doc, filePath))
    {
        m_loader->destroyDocument(doc);
        return false;
    }

    const int n = m_loader->documentPageCount(doc);
    if (n == 0)
    {
        m_loader->destroyDocument(doc);
        return false;
    }

    m_document = doc;
    m_pageCache.clear();
    m_thumbCache.clear();
    m_pageSizes.clear();
    m_pageSizes.resize(n);

    const int preload = qMin(n, kPreloadPageCount);
    for (int i = 0; i < preload; ++i)
    {
        m_pageSizes[i] = rawPageSize(i);
    }

    m_widget->setDocument(doc);
    m_widget->setZoomFactor(m_zoom);
    m_currentPage = 0;

    if (n > preload)
    {
        QTimer::singleShot(0, this, [this]()
        {
            ensureAllPageSizes();
        });
    }

    return true;
}
void QPdf_Backend::clear()
{
    if (m_renderPool)
    {
        m_renderPool->clear();
        m_renderPool->waitForDone();
    }
    m_pendingRenders.clear();

    if (m_document)
    {
        m_loader->documentClose(m_document);
        m_loader->destroyDocument(m_document);
        m_document = nullptr;
    }
    if (m_widget)
    {
        m_widget->setDocument(nullptr);
    }
    m_currentPage = 0;
    m_pageCache.clear();
    m_thumbCache.clear();
    m_pageSizes.clear();
}
int QPdf_Backend::pageCount() const
{
    if (!m_document)
    {
        return 0;
    }
    return m_loader->documentPageCount(m_document);
}
QSizeF QPdf_Backend::rawPageSize(int page) const
{
    if (!m_document || !m_loader)
    {
        return QSizeF();
    }
    QSizeF size = m_loader->documentPageSize(m_document, page);
    const int rot = m_loader->documentPageRotation(m_document, page);
    if (rot == 90 || rot == 270)
    {
        size.transpose();
    }
    return size;
}
QSizeF QPdf_Backend::pageSize(int page) const
{
    if (page < 0 || page >= m_pageSizes.size())
    {
        return QSizeF();
    }
    if (!m_pageSizes[page].isValid())
    {
        m_pageSizes[page] = rawPageSize(page);
    }
    return m_pageSizes[page];
}
QSizeF QPdf_Backend::estimatedPageSize(int page) const
{
    if (page < 0 || page >= m_pageSizes.size())
    {
        return QSizeF();
    }
    if (m_pageSizes[page].isValid())
    {
        return m_pageSizes[page];
    }
    if (!m_pageSizes.isEmpty() && m_pageSizes[0].isValid())
    {
        return m_pageSizes[0];
    }
    return QSizeF();
}
void QPdf_Backend::ensureAllPageSizes()
{
    bool changed = false;
    for (int i = 0; i < m_pageSizes.size(); ++i)
    {
        if (!m_pageSizes[i].isValid())
        {
            m_pageSizes[i] = rawPageSize(i);
            changed = true;
        }
    }
    if (changed && m_widget)
    {
        m_widget->rebuildLayout();
        m_widget->updateScrollBars();
        m_widget->viewport()->update();
    }
}
int QPdf_Backend::currentPage() const
{
    return m_currentPage;
}
void QPdf_Backend::setCurrentPage(int page)
{
    if (page < 0 || page >= pageCount())
    {
        return;
    }
    m_currentPage = page;
    if (m_widget && page < m_widget->m_pageLayouts.size())
    {
        const QPdf_PageLayout &pl = m_widget->m_pageLayouts[page];
        m_widget->verticalScrollBar()->setValue(static_cast<int>(pl.topLeft.y()));
        m_widget->horizontalScrollBar()->setValue(static_cast<int>(pl.topLeft.x()));
    }
    emit currentPageChanged();
}
QWidget *QPdf_Backend::widget()
{
    return m_widget;
}
void QPdf_Backend::setZoomFactor(qreal factor)
{
    m_zoom = factor;
    if (m_widget)
    {
        m_widget->setZoomFactor(factor);
    }
}
void QPdf_Backend::setZoomFactorAt(qreal factor, const QPoint &viewportPos)
{
    m_zoom = factor;
    if (m_widget)
    {
        m_widget->setZoomFactorAt(factor, viewportPos);
    }
}
qreal QPdf_Backend::zoomFactor() const
{
    return m_zoom;
}
void QPdf_Backend::setViewRotation(qreal degree)
{
    if (qFuzzyCompare(m_viewRotation, degree))
    {
        return;
    }
    m_viewRotation = degree;
    if (m_widget)
    {
        // 旋转影响砖墙布局,必须 rebuild
        m_widget->rebuildLayout();
        m_widget->updateScrollBars();
        m_widget->viewport()->update();
    }
}
qreal QPdf_Backend::viewRotation() const
{
    return m_viewRotation;
}
void QPdf_Backend::setPagesPerRow(int n)
{
    if (m_pagesPerRow == n)
    {
        return;
    }
    m_pagesPerRow = n;
    if (m_widget)
    {
        m_widget->rebuildLayout();
        m_widget->updateScrollBars();
        m_widget->viewport()->update();
    }
}
int QPdf_Backend::pagesPerRow() const
{
    return m_pagesPerRow;
}
void QPdf_Backend::setLowQualityMode(bool lowQuality)
{
    if (m_lowQuality == lowQuality)
    {
        return;
    }
    m_lowQuality = lowQuality;
    // 切换质量时清缓存,避免混用不同分辨率的图
    m_pageCache.clear();
    if (m_widget)
    {
        m_widget->viewport()->update();
    }
}
bool QPdf_Backend::lowQualityMode() const
{
    return m_lowQuality;
}
void QPdf_Backend::resetZoom()
{
    if (!m_widget || pageCount() == 0)
    {
        return;
    }
    const QSizeF page0 = pageSize(0);
    const QWidget *vp = m_widget->viewport();
    if (!vp || page0.width() <= 0 || page0.height() <= 0)
    {
        setZoomFactor(1.0);
        return;
    }
    const qreal viewWidth  = vp->width();
    const qreal viewHeight = vp->height();
    qreal zoom = qMin(viewWidth / page0.width(), viewHeight / page0.height());
    zoom *= 0.98;
    zoom = qBound(0.01, zoom, 100.0);
    setZoomFactor(zoom);
}
QWidget *QPdf_Backend::viewport() const
{
    return m_widget ? m_widget->viewport() : nullptr;
}
int QPdf_Backend::getRenderIndex() const
{
    return 0;
}
QPointF QPdf_Backend::mapPagePointToViewport(int page, const QPointF &pagePt) const
{
    return m_widget ? m_widget->mapPagePointToViewport(page, pagePt) : QPointF();
}
QRectF QPdf_Backend::mapPageRectToViewport(int page, const QRectF &pageRect) const
{
    return m_widget ? m_widget->mapPageRectToViewport(page, pageRect) : QRectF();
}
bool QPdf_Backend::mapViewportToPage(const QPoint &pos, int *page, QPointF *pagePos) const
{
    return m_widget ? m_widget->mapViewportToPage(pos, page, pagePos) : false;
}
QImage *QPdf_Backend::getCachedPageImage(int page, qreal zoom) const
{
    const int zoomMilli = qRound(zoom * 1000.0);
    const QPair<int, int> key(page, zoomMilli);
    return m_pageCache.object(key);
}
QImage *QPdf_Backend::getOrCreateThumbnail(int page) const
{
    QImage *cached = m_thumbCache.object(page);
    if (cached)
    {
        return cached;
    }
    if (!m_document || !m_loader)
    {
        return nullptr;
    }
    const QSizeF pagePt = pageSize(page);
    if (pagePt.width() <= 0 || pagePt.height() <= 0)
    {
        return nullptr;
    }
    const qreal scale = kThumbWidth / pagePt.width();
    const int pxW = kThumbWidth;
    const int pxH = qMax(1, static_cast<int>(::ceil(pagePt.height() * scale)));
    QImage img = m_loader->documentRender(m_document, page, QSize(pxW, pxH));
    if (img.isNull())
    {
        return nullptr;
    }
    QImage *heap = new QImage(img);
    m_thumbCache.insert(page, heap, 1);
    return m_thumbCache.object(page);
}
QImage QPdf_Backend::renderPageSync(int page, qreal zoom, bool lowQuality)
{
    if (!m_document || !m_loader)
    {
        return QImage();
    }
    const QSizeF pagePt = pageSize(page);
    const qreal effectiveZoom = lowQuality ? zoom * 0.5 : zoom;
    int pxW = static_cast<int>(::ceil(pagePt.width()  * effectiveZoom));
    int pxH = static_cast<int>(::ceil(pagePt.height() * effectiveZoom));
    if (pxW <= 0 || pxH <= 0)
    {
        return QImage();
    }

    // 限制最大渲染尺寸,防止放大时分配失败导致高清图始终出不来
    if (pxW > kMaxRenderDim || pxH > kMaxRenderDim
        || static_cast<qint64>(pxW) * pxH > kMaxRenderPixels)
    {
        const qreal s1 = static_cast<qreal>(kMaxRenderDim) / qMax(pxW, pxH);
        const qreal s2 = ::sqrt(static_cast<qreal>(kMaxRenderPixels)
                                   / (static_cast<qreal>(pxW) * pxH));
        const qreal s  = qMin(qMin(s1, s2), 1.0);
        pxW = qMax(1, static_cast<int>(pxW * s));
        pxH = qMax(1, static_cast<int>(pxH * s));
    }

    return m_loader->documentRender(m_document, page, QSize(pxW, pxH));
}
void QPdf_Backend::requestPageAsync(int page, qreal zoom)
{
    if (!m_document || !m_loader || !m_renderPool)
    {
        return;
    }
    const int zoomMilli = qRound(zoom * 1000.0);
    const QPair<int, int> key(page, zoomMilli);
    if (m_pageCache.contains(key) || m_pendingRenders.contains(key))
    {
        return;
    }
    m_pendingRenders.insert(key);
    const bool lowQuality = m_lowQuality;

    QFutureWatcher<QImage> *watcher = new QFutureWatcher<QImage>(this);
    connect(watcher, &QFutureWatcher<QImage>::finished, this, [this, watcher, key, page, zoomMilli]()
    {
        const QImage img = watcher->result();
        watcher->deleteLater();
        m_pendingRenders.remove(key);
        if (img.isNull())
        {
            return;
        }
        QImage *heap = new QImage(img);
        // [patch:32bit_atomic_cache_pro] 钳制 cost 到 INT_MAX
        const qint64 _bytes = static_cast<qint64>(heap->width())
                            * static_cast<qint64>(heap->height())
                            * static_cast<qint64>(heap->depth()) / 8;
        const int _cost = static_cast<int>(qMin<qint64>(_bytes, std::numeric_limits<int>::max()));
        m_pageCache.insert(key, heap, qMax(1, _cost));
        emit pageRendered(page, zoomMilli);
    });
    watcher->setFuture(QtConcurrent::run(m_renderPool, [this, page, zoom, lowQuality]()
    {
        return renderPageSync(page, zoom, lowQuality);
    }));
}
void QPdf_Backend::paintPage(QPainter *painter, int page, qreal zoom,
                             const QRectF &visiblePageRect)
{
    if (!painter)
    {
        return;
    }

    QImage *img = getCachedPageImage(page, zoom);
    if (img && !img->isNull())
    {
        if (visiblePageRect.isNull() || visiblePageRect.isEmpty())
        {
            painter->drawImage(QPoint(0, 0), *img);
            return;
        }
        const QSizeF pagePt = pageSize(page);
        if (pagePt.width() <= 0 || pagePt.height() <= 0)
        {
            return;
        }

        // img 像素 / 页面逻辑点 的真实比
        // 高清时 == zoom;低质量时 == zoom * 0.5
        const qreal pageToImgScale = img->width() / pagePt.width();

        const int ix  = static_cast<int>(::floor(visiblePageRect.left()   * pageToImgScale));
        const int iy  = static_cast<int>(::floor(visiblePageRect.top()    * pageToImgScale));
        const int ix2 = static_cast<int>(::ceil (visiblePageRect.right()  * pageToImgScale)) + 1;
        const int iy2 = static_cast<int>(::ceil (visiblePageRect.bottom() * pageToImgScale)) + 1;
        QRect srcRect(ix, iy, ix2 - ix, iy2 - iy);
        srcRect = srcRect.intersected(QRect(0, 0, img->width(), img->height()));
        if (srcRect.isEmpty())
        {
            painter->drawImage(QPoint(0, 0), *img);
            return;
        }

        // 源像素 → 页面逻辑点 * zoom
        // 高清时 dstScale = 1;低质量时 dstScale = 2
        const qreal dstScale = zoom / pageToImgScale;
        QRectF dstRect(srcRect.x() * dstScale,
                       srcRect.y() * dstScale,
                       srcRect.width()  * dstScale,
                       srcRect.height() * dstScale);
        painter->drawImage(dstRect, *img, srcRect);
        return;
    }

    const QSizeF pagePt = pageSize(page);
    const QRectF targetRect(0, 0, pagePt.width() * zoom, pagePt.height() * zoom);
    QImage *thumb = getOrCreateThumbnail(page);
    if (thumb && !thumb->isNull())
    {
        painter->setRenderHint(QPainter::SmoothPixmapTransform, true);
        painter->drawImage(targetRect, *thumb, thumb->rect());
    }
    requestPageAsync(page, zoom);
}
void *QPdf_Backend::getQPdfDocument() const
{
    return m_document;
}
QAbstractScrollArea *QPdf_Backend::getQPdfView() const
{
    return m_widget;
}

// ---------------- QPdfViewWidget ----------------

QPdfViewWidget::QPdfViewWidget(QPdf_Backend *backend, QWidget *parent)
    : QAbstractScrollArea(parent)
    , m_backend(backend)
{
    setMouseTracking(true);
    setFrameShape(QFrame::NoFrame);
    setAttribute(Qt::WA_TranslucentBackground);
    setStyleSheet("background: transparent;");
    setAutoFillBackground(false);

    setVerticalScrollBar(new No_Style_ScrollBar(Qt::Vertical, this));
    setHorizontalScrollBar(new No_Style_ScrollBar(Qt::Horizontal, this));

    connect(horizontalScrollBar(), &QScrollBar::valueChanged, this, &QPdfViewWidget::onScrollBarChanged);
    connect(verticalScrollBar(), &QScrollBar::valueChanged, this, &QPdfViewWidget::onScrollBarChanged);
}
void QPdfViewWidget::setZoomFactor(qreal zoom)
{
    setZoomFactorAt(zoom, viewport()->rect().center());
}
void QPdfViewWidget::setZoomFactorAt(qreal zoom, const QPoint &anchor)
{
    if (qFuzzyCompare(zoom, m_zoom))
    {
        return;
    }

    int page = -1;
    QPointF pagePos;
    bool hasAnchor = false;
    if (m_document && m_backend && m_backend->pageCount() > 0)
    {
        hasAnchor = mapViewportToPage(anchor, &page, &pagePos);
    }

    m_zoom = zoom;
    rebuildLayout();
    updateScrollBars();

    if (hasAnchor && page >= 0 && page < m_pageLayouts.size())
    {
        const QPdf_PageLayout &pl = m_pageLayouts[page];
        const qreal angle = m_backend ? m_backend->viewRotation() : 0.0;

        // anchor 是 viewport 坐标;逆旋转得到"未旋转的 anchor 位置"
        QPointF anchorUnrot = QPointF(anchor);
        if (!qFuzzyIsNull(angle))
        {
            const QPointF c(viewport()->width() / 2.0, viewport()->height() / 2.0);
            QTransform t;
            t.translate(c.x(), c.y());
            t.rotate(-angle);
            t.translate(-c.x(), -c.y());
            anchorUnrot = t.map(anchorUnrot);
        }

        // P_v = R(angle) * (P_d + centerOffset - scroll)
        // P_v == anchorUnrot ⇒ scroll = pl.topLeft + pagePos*zoom + centerOffset - anchorUnrot
        const int newH = qBound(0,
            static_cast<int>(pl.topLeft.x() + pagePos.x() * m_zoom + m_centerOffset.x() - anchorUnrot.x()),
            horizontalScrollBar()->maximum());
        const int newV = qBound(0,
            static_cast<int>(pl.topLeft.y() + pagePos.y() * m_zoom + m_centerOffset.y() - anchorUnrot.y()),
            verticalScrollBar()->maximum());

        horizontalScrollBar()->blockSignals(true);
        verticalScrollBar()->blockSignals(true);
        horizontalScrollBar()->setValue(newH);
        verticalScrollBar()->setValue(newV);
        horizontalScrollBar()->blockSignals(false);
        verticalScrollBar()->blockSignals(false);
    }

    updateCurrentPage();
    viewport()->update();
}
qreal QPdfViewWidget::zoomFactor() const
{
    return m_zoom;
}
void QPdfViewWidget::setDocument(void *doc)
{
    m_document = doc;
    rebuildLayout();
    updateScrollBars();
    viewport()->update();
    updateCurrentPage();
}
void QPdfViewWidget::rebuildLayout()
{
    m_pageLayouts.clear();
    if (!m_document || !m_backend)
    {
        return;
    }
    const int n = m_backend->pageCount();
    if (n <= 0)
    {
        return;
    }

    int perRow = m_backend->pagesPerRow();
    if (perRow <= 0)
    {
        perRow = n;
    }
    if (perRow > n)
    {
        perRow = n;
    }

    const qreal angle = m_backend->viewRotation();
    const bool brickMode = (!qFuzzyIsNull(angle) && perRow > 1);

    m_pageLayouts.resize(n);
    for (int i = 0; i < n; ++i)
    {
        const QSizeF sz = m_backend->estimatedPageSize(i);
        m_pageLayouts[i].width  = static_cast<int>(::ceil(sz.width()  * m_zoom));
        m_pageLayouts[i].height = static_cast<int>(::ceil(sz.height() * m_zoom));
    }

    qreal y = 0.0;
    int rowIndex = 0;
    for (int i = 0; i < n; i += perRow)
    {
        const int rowEnd = qMin(i + perRow, n);
        int rowHeight = 0;
        for (int j = i; j < rowEnd; ++j)
        {
            rowHeight = qMax(rowHeight, m_pageLayouts[j].height);
        }

        qreal x = 0.0;
        if (brickMode && (rowIndex % 2 == 1))
        {
            x += m_pageLayouts[i].width / 2.0;
        }

        for (int j = i; j < rowEnd; ++j)
        {
            const qreal cellY = y + (rowHeight - m_pageLayouts[j].height) / 2.0;
            m_pageLayouts[j].topLeft = QPointF(x, cellY);
            x += m_pageLayouts[j].width + kPageSpacing;
        }
        y += rowHeight + kPageSpacing;
        ++rowIndex;
    }

    // 归一化到原点
    qreal minPageX = std::numeric_limits<qreal>::max();
    qreal maxPageX = std::numeric_limits<qreal>::lowest();
    qreal minPageY = std::numeric_limits<qreal>::max();
    qreal maxPageY = std::numeric_limits<qreal>::lowest();
    for (const QPdf_PageLayout &pl : m_pageLayouts)
    {
        minPageX = qMin(minPageX, pl.topLeft.x());
        minPageY = qMin(minPageY, pl.topLeft.y());
        maxPageX = qMax(maxPageX, pl.topLeft.x() + pl.width);
        maxPageY = qMax(maxPageY, pl.topLeft.y() + pl.height);
    }
    const QPointF offset(-minPageX, -minPageY);
    for (QPdf_PageLayout &pl : m_pageLayouts)
    {
        pl.topLeft += offset;
    }
    m_documentSize = QSizeF(maxPageX - minPageX, maxPageY - minPageY);
}
void QPdfViewWidget::updateScrollBars()
{
    if (!m_document || m_pageLayouts.isEmpty())
    {
        horizontalScrollBar()->setRange(0, 0);
        verticalScrollBar()->setRange(0, 0);
        m_centerOffset = QPointF();
        return;
    }

    // 旋转后的包围盒(以 viewport 中心为旋转中心)
    QRectF bounds(0, 0, m_documentSize.width(), m_documentSize.height());
    const qreal angle = m_backend ? m_backend->viewRotation() : 0.0;
    if (!qFuzzyIsNull(angle))
    {
        QTransform t;
        const QPointF c(viewport()->width() / 2.0, viewport()->height() / 2.0);
        t.translate(c.x(), c.y());
        t.rotate(angle);
        t.translate(-c.x(), -c.y());
        bounds = t.mapRect(bounds);
    }

    const int vpW = viewport()->width();
    const int vpH = viewport()->height();
    const int totalW = static_cast<int>(::ceil(bounds.width()));
    const int totalH = static_cast<int>(::ceil(bounds.height()));

    horizontalScrollBar()->setRange(0, qMax(0, totalW - vpW));
    verticalScrollBar()->setRange(0, qMax(0, totalH - vpH));
    horizontalScrollBar()->setPageStep(vpW);
    verticalScrollBar()->setPageStep(vpH);

    // centerOffset 让内容在 viewport 中居中
    const int extraX = qMax(0, vpW - static_cast<int>(bounds.width()));
    const int extraY = qMax(0, vpH - static_cast<int>(bounds.height()));
    m_centerOffset = QPointF(extraX / 2.0, extraY / 2.0);
}
QPointF QPdfViewWidget::mapViewportToDoc(const QPointF &vp) const
{
    QPointF p = vp;

    // 1. 逆旋转(绕 viewport 中心)
    const qreal angle = m_backend ? m_backend->viewRotation() : 0.0;
    if (!qFuzzyIsNull(angle))
    {
        const QPointF c(viewport()->width() / 2.0, viewport()->height() / 2.0);
        QTransform t;
        t.translate(c.x(), c.y());
        t.rotate(-angle);
        t.translate(-c.x(), -c.y());
        p = t.map(p);
    }

    // 2. 撤销 centerOffset
    p -= m_centerOffset;

    // 3. 撤销滚动
    p += QPointF(horizontalScrollBar()->value(), verticalScrollBar()->value());

    return p;
}
QPointF QPdfViewWidget::mapPagePointToViewport(int page, const QPointF &pagePt) const
{
    if (page < 0 || page >= m_pageLayouts.size())
    {
        return QPointF();
    }
    const QPdf_PageLayout &pl = m_pageLayouts[page];
    QPointF docPt(pl.topLeft.x() + pagePt.x() * m_zoom,
                  pl.topLeft.y() + pagePt.y() * m_zoom);
    docPt += m_centerOffset;
    docPt -= QPointF(horizontalScrollBar()->value(), verticalScrollBar()->value());
    const qreal angle = m_backend ? m_backend->viewRotation() : 0.0;
    if (!qFuzzyIsNull(angle))
    {
        const QPointF c(viewport()->width() / 2.0, viewport()->height() / 2.0);
        QTransform t;
        t.translate(c.x(), c.y());
        t.rotate(angle);
        t.translate(-c.x(), -c.y());
        docPt = t.map(docPt);
    }
    return docPt;
}
QRectF QPdfViewWidget::mapPageRectToViewport(int page, const QRectF &pageRect) const
{
    if (page < 0 || page >= m_pageLayouts.size())
    {
        return QRectF();
    }
    const QPdf_PageLayout &pl = m_pageLayouts[page];
    QRectF docRect(pl.topLeft.x() + pageRect.x() * m_zoom,
                   pl.topLeft.y() + pageRect.y() * m_zoom,
                   pageRect.width() * m_zoom,
                   pageRect.height() * m_zoom);
    QPointF tl = docRect.topLeft();
    QPointF br = docRect.bottomRight();
    tl += m_centerOffset;
    br += m_centerOffset;
    const QPointF scroll(horizontalScrollBar()->value(), verticalScrollBar()->value());
    tl -= scroll;
    br -= scroll;
    const qreal angle = m_backend ? m_backend->viewRotation() : 0.0;
    if (!qFuzzyIsNull(angle))
    {
        const QPointF c(viewport()->width() / 2.0, viewport()->height() / 2.0);
        QTransform t;
        t.translate(c.x(), c.y());
        t.rotate(angle);
        t.translate(-c.x(), -c.y());
        tl = t.map(tl);
        br = t.map(br);
    }
    return QRectF(tl, br).normalized();
}
bool QPdfViewWidget::mapViewportToPage(const QPoint &pos, int *page, QPointF *pagePos) const
{
    if (!m_document || m_pageLayouts.isEmpty() || !page || !pagePos)
    {
        return false;
    }
    const QPointF docPt = mapViewportToDoc(QPointF(pos));
    for (int i = 0; i < m_pageLayouts.size(); ++i)
    {
        const QPdf_PageLayout &pl = m_pageLayouts[i];
        QRectF pageRect(pl.topLeft, QSizeF(pl.width, pl.height));
        if (pageRect.contains(docPt))
        {
            const QSizeF szPt = m_backend->estimatedPageSize(i);
            qreal px = (docPt.x() - pl.topLeft.x()) / m_zoom;
            qreal py = (docPt.y() - pl.topLeft.y()) / m_zoom;
            px = qBound(0.0, px, szPt.width());
            py = qBound(0.0, py, szPt.height());
            *page = i;
            *pagePos = QPointF(px, py);
            return true;
        }
    }
    return false;
}
void QPdfViewWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(viewport());
    painter.fillRect(viewport()->rect(), Qt::transparent);

    if (!m_document || m_pageLayouts.isEmpty())
    {
        return;
    }

    const qreal angle = m_backend ? m_backend->viewRotation() : 0.0;
    const QPointF c(viewport()->width() / 2.0, viewport()->height() / 2.0);
    if (!qFuzzyIsNull(angle))
    {
        painter.translate(c.x(), c.y());
        painter.rotate(angle);
        painter.translate(-c.x(), -c.y());
    }
    painter.translate(m_centerOffset);
    painter.translate(-horizontalScrollBar()->value(), -verticalScrollBar()->value());

    // 用 viewport 四角映射回 doc,取包围盒(旋转时两点不够)
    const QPointF p1 = mapViewportToDoc(QPointF(0, 0));
    const QPointF p2 = mapViewportToDoc(QPointF(viewport()->width(), 0));
    const QPointF p3 = mapViewportToDoc(QPointF(0, viewport()->height()));
    const QPointF p4 = mapViewportToDoc(QPointF(viewport()->width(), viewport()->height()));
    const qreal minX = qMin(qMin(p1.x(), p2.x()), qMin(p3.x(), p4.x()));
    const qreal minY = qMin(qMin(p1.y(), p2.y()), qMin(p3.y(), p4.y()));
    const qreal maxX = qMax(qMax(p1.x(), p2.x()), qMax(p3.x(), p4.x()));
    const qreal maxY = qMax(qMax(p1.y(), p2.y()), qMax(p3.y(), p4.y()));
    const QRectF visibleDocRect(minX, minY, maxX - minX, maxY - minY);

    for (int i = 0; i < m_pageLayouts.size(); ++i)
    {
        const QPdf_PageLayout &pl = m_pageLayouts[i];
        QRectF pageRect(pl.topLeft, QSizeF(pl.width, pl.height));
        if (!pageRect.intersects(visibleDocRect))
        {
            continue;
        }
        const QRectF visibleInPage((visibleDocRect.left() - pl.topLeft.x()) / m_zoom,
                                   (visibleDocRect.top()  - pl.topLeft.y()) / m_zoom,
                                   visibleDocRect.width() / m_zoom,
                                   visibleDocRect.height() / m_zoom);
        painter.save();
        painter.setClipRect(pageRect);
        painter.translate(pageRect.topLeft());
        m_backend->paintPage(&painter, i, m_zoom, visibleInPage);
        painter.restore();
    }
}
void QPdfViewWidget::resizeEvent(QResizeEvent *event)
{
    QAbstractScrollArea::resizeEvent(event);
    updateScrollBars();
    viewport()->update();
}
void QPdfViewWidget::wheelEvent(QWheelEvent *event)
{
    event->ignore();
}
void QPdfViewWidget::onScrollBarChanged()
{
    updateCurrentPage();
    viewport()->update();
}
void QPdfViewWidget::onPageRendered(int, int)
{
    viewport()->update();
}
void QPdfViewWidget::updateCurrentPage()
{
    if (!m_document || m_pageLayouts.isEmpty())
    {
        return;
    }
    const QPoint center = viewport()->rect().center();
    int page = -1;
    QPointF pagePos;
    if (mapViewportToPage(center, &page, &pagePos))
    {
        if (page >= 0 && page != m_backend->m_currentPage)
        {
            m_backend->m_currentPage = page;
            emit m_backend->currentPageChanged();
        }
    }
}
QSize QPdfViewWidget::pagePixelSize(int page, qreal zoom) const
{
    const QSizeF szPt = m_backend->estimatedPageSize(page);
    return QSize(static_cast<int>(::ceil(szPt.width() * zoom)),
                 static_cast<int>(::ceil(szPt.height() * zoom)));
}
