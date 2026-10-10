#include "rsvg_loader.h"

#include "global_loader.h"

std::atomic<Rsvg_Loader *> Rsvg_Loader::m_instance{nullptr};
std::mutex Rsvg_Loader::m_mutex;

Rsvg_Loader *Rsvg_Loader::instance()
{
    auto *tmp = m_instance.load(std::memory_order_acquire);
    if (!tmp)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.load(std::memory_order_relaxed);
        if (!tmp)
        {
            tmp = new Rsvg_Loader();
            m_instance.store(tmp, std::memory_order_release);
        }
    }
    return tmp;
}
void Rsvg_Loader::cleanup()
{
    Rsvg_Loader *tmp = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.exchange(nullptr, std::memory_order_acq_rel);
    }
    if (tmp)
    {
        delete tmp;
    }
}

Rsvg_Loader::Rsvg_Loader()
{
    loadLibrary();
}
Rsvg_Loader::~Rsvg_Loader()
{}
int Rsvg_Loader::loadLibrary(bool force)
{
    return Global_Loader::instance()->loadLibrary(
                {Global_Loader::defaultPath_librsvg, "librsvg-2.so.2.40.0", "librsvg-2.so.2", "librsvg-2"},
                {
                    {reinterpret_cast<void**>(&m_rsvg_handle_new_from_file),    {"rsvg_handle_new_from_file"}},
                    {reinterpret_cast<void**>(&m_rsvg_handle_get_dimensions),   {"rsvg_handle_get_dimensions"}},
                    {reinterpret_cast<void**>(&m_rsvg_handle_render_cairo),     {"rsvg_handle_render_cairo"}},
                    {reinterpret_cast<void**>(&m_g_object_unref),               {"g_object_unref"}}
                },
                "librsvg-2",
                force);
}
bool Rsvg_Loader::isLoaded() const
{
    return Global_Loader::instance()->isLoaded("librsvg-2");
}
P_Version Rsvg_Loader::loader_version()
{
    return P_Version{0, 0, 1};
}
RsvgHandle* Rsvg_Loader::rsvg_handle_new_from_file(const char *file_name, GError **error)
{
    return m_rsvg_handle_new_from_file ? m_rsvg_handle_new_from_file(file_name, error) : nullptr;
}
void Rsvg_Loader::rsvg_handle_get_dimensions(RsvgHandle *handle, RsvgDimensionData *dimension_data)
{
    if (m_rsvg_handle_get_dimensions)
        m_rsvg_handle_get_dimensions(handle, dimension_data);
}
void Rsvg_Loader::rsvg_handle_render_cairo(RsvgHandle *handle, cairo_t *cr)
{
    if (m_rsvg_handle_render_cairo)
        m_rsvg_handle_render_cairo(handle, cr);
}
void Rsvg_Loader::g_object_unref(void *object)
{
    if (m_g_object_unref)
        m_g_object_unref(object);
}
