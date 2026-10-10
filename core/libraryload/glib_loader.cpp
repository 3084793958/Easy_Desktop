#include "glib_loader.h"
#include "global_loader.h"

std::atomic<Glib_Loader *> Glib_Loader::m_instance{nullptr};
std::mutex Glib_Loader::m_mutex;

Glib_Loader *Glib_Loader::instance()
{
    auto *tmp = m_instance.load(std::memory_order_acquire);
    if (!tmp)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.load(std::memory_order_relaxed);
        if (!tmp)
        {
            tmp = new Glib_Loader();
            m_instance.store(tmp, std::memory_order_release);
        }
    }
    return tmp;
}
void Glib_Loader::cleanup()
{
    Glib_Loader *tmp = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.exchange(nullptr, std::memory_order_acq_rel);
    }
    if (tmp)
    {
        delete tmp;
    }
}

Glib_Loader::Glib_Loader()
{
    loadLibrary();
}
Glib_Loader::~Glib_Loader()
{}
int Glib_Loader::loadLibrary(bool force)
{
    return Global_Loader::instance()->loadLibrary(
                {Global_Loader::defaultPath_libglib, "libglib-2.0.so.0.7400.0", "libglib-2.0.so.0", "libglib-2.0"},
                {
                    {reinterpret_cast<void**>(&m_error_free), {"g_error_free"}}
                },
                "libglib-2.0",
                force);
}
bool Glib_Loader::isLoaded() const
{
    return Global_Loader::instance()->isLoaded("libglib-2.0");
}
P_Version Glib_Loader::loader_version()
{
    return P_Version{0, 0, 1};
}
void Glib_Loader::g_error_free(GError *error)
{
    if (m_error_free && error)
    {
        m_error_free(error);
    }
}
