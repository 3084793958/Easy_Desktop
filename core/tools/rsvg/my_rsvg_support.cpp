#include <QPainter>
#include <QStyleOptionGraphicsItem>
#include <QWidget>
#include <cmath>
#include <QTimer>

#include "my_rsvg_support.h"
#include "core/libraryload/rsvg_loader.h"
#include "core/libraryload/cairo_loader.h"
#include "core/libraryload/glib_loader.h"
#include "core/libraryload/qsvg_loader.h"

RsvgGraphicsItem::RsvgGraphicsItem(const QString &filePath, QGraphicsItem *parent, bool useQtSvg)
    : QGraphicsItem(parent)
    , m_filePath(filePath)
    , m_useQtSvg(useQtSvg)
{
    if (!m_useQtSvg)
    {
        auto loader = Rsvg_Loader::instance();
        auto glib_loader = Glib_Loader::instance();
        if (loader->isLoaded())
        {
            GError *error = nullptr;
            m_handle = loader->rsvg_handle_new_from_file(m_filePath.toUtf8().constData(), &error);
            if (!m_handle || error)
            {
                if (error)
                {
                    glib_loader->g_error_free(error);
                }
                m_valid = false;
                return;
            }

            RsvgDimensionData dim;
            loader->rsvg_handle_get_dimensions(m_handle, &dim);
            m_svgSize = QSizeF(dim.width, dim.height);
            m_valid = true;
            return;
        }
    }
    else
    {
        QSvg_Loader *loader = QSvg_Loader::instance();
        if (!loader->isLoaded())
        {
            m_valid = false;
            return;
        }
        m_svgRenderer = loader->create(m_filePath);
        if (loader->isValid(m_svgRenderer))
        {
            m_svgSize = loader->defaultSize(m_svgRenderer);
            m_valid = true;
            return;
        }
    }

    m_valid = false;
}
RsvgGraphicsItem::~RsvgGraphicsItem()
{
    if (m_handle)
    {
        auto loader = Rsvg_Loader::instance();
        if (loader->isLoaded())
        {
            loader->g_object_unref(m_handle);
        }
        m_handle = nullptr;
    }
    if (m_svgRenderer)
    {
        QSvg_Loader *loader = QSvg_Loader::instance();
        if (loader->isLoaded())
        {
            loader->destroy(m_svgRenderer);
        }
        m_svgRenderer = nullptr;
    }
}
bool RsvgGraphicsItem::isValid() const
{
    return m_valid;
}
QRectF RsvgGraphicsItem::boundingRect() const
{
    return QRectF(QPointF(0, 0), m_svgSize);
}
void RsvgGraphicsItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *)
{
    if (!m_valid)
    {
        return;
    }

    if (m_useQtSvg && !m_svgRenderer)
    {
        return;
    }
    if (!m_useQtSvg && !m_handle)
    {
        return;
    }

    if (m_useQtSvg)
    {
        QSvg_Loader *loader = QSvg_Loader::instance();
        if (!loader->isLoaded())
        {
            return;
        }
        QRectF exposed = option->exposedRect;
        if (exposed.isEmpty())
        {
            exposed = boundingRect();
        }
        exposed.adjust(-1, -1, 1, 1);

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);

        loader->render(m_svgRenderer, painter, exposed);

        painter->restore();
        return;
    }

    auto loader = Rsvg_Loader::instance();
    auto Cairo_Loader = Cairo_Loader::instance();
    if (!loader->isLoaded() || !Cairo_Loader->isLoaded())
    {
        return;
    }

    QRectF exposed = option->exposedRect;
    if (exposed.isEmpty())
    {
        exposed = boundingRect();
    }
    exposed.adjust(-1, -1, 1, 1);

    const QTransform &transform = painter->transform();
    QRectF deviceRect = transform.mapRect(exposed);
    int devW = qMax(1, qRound(deviceRect.width()));
    int devH = qMax(1, qRound(deviceRect.height()));

    QImage image(devW, devH, QImage::Format_ARGB32);
    image.fill(Qt::transparent);

    cairo_surface_t *surface = Cairo_Loader->cairo_image_surface_create_for_data(image.bits(), 0/*CAIRO_FORMAT_ARGB32*/, devW, devH, image.bytesPerLine());
    cairo_t *cr = Cairo_Loader->cairo_create(surface);

    const QTransform t = painter->transform();
    const QPointF tl = deviceRect.topLeft();
    QTransform combined;
    combined.translate(-tl.x(), -tl.y());
    combined = t * combined;

    Cairo_Loader->cairo_set_matrix(cr,
        combined.m11(), combined.m12(),
        combined.m21(), combined.m22(),
        combined.dx(),  combined.dy());

    loader->rsvg_handle_render_cairo(m_handle, cr);//渲染

    Cairo_Loader->cairo_destroy(cr);
    Cairo_Loader->cairo_surface_destroy(surface);

    painter->save();
    painter->setTransform(QTransform());
    painter->drawImage(deviceRect.topLeft(), image);
    painter->restore();
}
