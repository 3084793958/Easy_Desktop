#include "cairo_loader.h"
#include "global_loader.h"

std::atomic<Cairo_Loader *> Cairo_Loader::m_instance{nullptr};
std::mutex Cairo_Loader::m_mutex;

Cairo_Loader *Cairo_Loader::instance()
{
    auto *tmp = m_instance.load(std::memory_order_acquire);
    if (!tmp)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.load(std::memory_order_relaxed);
        if (!tmp)
        {
            tmp = new Cairo_Loader();
            m_instance.store(tmp, std::memory_order_release);
        }
    }
    return tmp;
}
void Cairo_Loader::cleanup()
{
    Cairo_Loader *tmp = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.exchange(nullptr, std::memory_order_acq_rel);
    }
    if (tmp)
    {
        delete tmp;
    }
}

Cairo_Loader::Cairo_Loader()
{
    loadLibrary();
}
Cairo_Loader::~Cairo_Loader()
{}
int Cairo_Loader::loadLibrary(bool force)
{
    return Global_Loader::instance()->loadLibrary(
                {Global_Loader::defaultPath_libcairo, "libcairo.so.2.11600.0", "libcairo.so.2", "libcairo"},
                {
                    {reinterpret_cast<void**>(&m_image_surface_create_for_data), {"cairo_image_surface_create_for_data"}},
                    {reinterpret_cast<void**>(&m_create),                         {"cairo_create"}},
                    {reinterpret_cast<void**>(&m_translate),                      {"cairo_translate"}},
                    {reinterpret_cast<void**>(&m_scale),                          {"cairo_scale"}},
                    {reinterpret_cast<void**>(&m_set_matrix),                     {"cairo_set_matrix"}},
                    {reinterpret_cast<void**>(&m_destroy),                        {"cairo_destroy"}},
                    {reinterpret_cast<void**>(&m_surface_destroy),                {"cairo_surface_destroy"}}
                },
                "libcairo",
                force);
}
bool Cairo_Loader::isLoaded() const
{
    return Global_Loader::instance()->isLoaded("libcairo");
}
P_Version Cairo_Loader::loader_version()
{
    return P_Version{0, 0, 1};
}

cairo_surface_t* Cairo_Loader::cairo_image_surface_create_for_data(unsigned char *data,
                                                                  int format,
                                                                  int width,
                                                                  int height,
                                                                  int stride)
{
    return m_image_surface_create_for_data ? m_image_surface_create_for_data(data, format, width, height, stride) : nullptr;
}
cairo_t* Cairo_Loader::cairo_create(cairo_surface_t *surface)
{
    return m_create ? m_create(surface) : nullptr;
}
void Cairo_Loader::cairo_translate(cairo_t *cr, double tx, double ty)
{
    if (m_translate) m_translate(cr, tx, ty);
}
void Cairo_Loader::cairo_scale(cairo_t *cr, double sx, double sy)
{
    if (m_scale) m_scale(cr, sx, sy);
}
void Cairo_Loader::cairo_set_matrix(cairo_t *cr,
                                    double xx, double yx,
                                    double xy, double yy,
                                    double x0, double y0)
{
    if (!m_set_matrix)
    {
        return;
    }
    // 本地构造字段顺序与 cairo_matrix_t 完全一致的结构体
    struct LocalMatrix
    {
        double xx;
        double yx;
        double xy;
        double yy;
        double x0;
        double y0;
    };
    LocalMatrix mat;
    mat.xx = xx;
    mat.yx = yx;
    mat.xy = xy;
    mat.yy = yy;
    mat.x0 = x0;
    mat.y0 = y0;
    m_set_matrix(cr, reinterpret_cast<const void *>(&mat));
}
void Cairo_Loader::cairo_destroy(cairo_t *cr)
{
    if (m_destroy) m_destroy(cr);
}
void Cairo_Loader::cairo_surface_destroy(cairo_surface_t *surface)
{
    if (m_surface_destroy) m_surface_destroy(surface);
}
