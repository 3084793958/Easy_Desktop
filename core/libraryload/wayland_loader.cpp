#include "wayland_loader.h"
#include "core/libraryload/global_loader.h"
#include "core/libraryload/compile_header/wayland_internal_types.h"
#include "core/libraryload/compile_header/wlr_layer_shell_abi.h"

#include <cstdarg>

#define EASYDESKTOP_WL_DISPLAY_GET_REGISTRY  1
#define EASYDESKTOP_WL_REGISTRY_BIND         0
#define EASYDESKTOP_WL_SURFACE_COMMIT        6

extern "C"
{

static const struct wl_message zwlr_layer_shell_v1_requests[] =
{
    {"get_layer_surface", "no?ous", nullptr},
    {"destroy", "2", nullptr},
};

const struct wl_interface zwlr_layer_shell_v1_interface =
{
    "zwlr_layer_shell_v1", 4,
    2, zwlr_layer_shell_v1_requests,
    0, nullptr,
};

static const struct wl_message zwlr_layer_surface_v1_requests[] =
{
    {"set_size", "uu", nullptr},
    {"set_anchor", "u", nullptr},
    {"set_exclusive_zone", "i", nullptr},
    {"set_margin", "iiii", nullptr},
    {"set_keyboard_interactivity", "u", nullptr},
    {"get_popup", "o", nullptr},
    {"ack_configure", "u", nullptr},
    {"destroy", "", nullptr},
};

static const struct wl_message zwlr_layer_surface_v1_events[] =
{
    {"configure", "uuu", nullptr},
    {"closed", "", nullptr},
};

const struct wl_interface zwlr_layer_surface_v1_interface =
{
    "zwlr_layer_surface_v1", 4,
    8, zwlr_layer_surface_v1_requests,
    2, zwlr_layer_surface_v1_events,
};

}

std::atomic<Wayland_Loader *> Wayland_Loader::m_instance{nullptr};
std::mutex Wayland_Loader::m_mutex;

Wayland_Loader *Wayland_Loader::instance()
{
    auto *tmp = m_instance.load(std::memory_order_acquire);
    if (!tmp)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.load(std::memory_order_relaxed);
        if (!tmp)
        {
            tmp = new Wayland_Loader();
            m_instance.store(tmp, std::memory_order_release);
        }
    }
    return tmp;
}
void Wayland_Loader::cleanup()
{
    Wayland_Loader *tmp = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.exchange(nullptr, std::memory_order_acq_rel);
    }
    if (tmp)
    {
        delete tmp;
    }
}
Wayland_Loader::Wayland_Loader()
{
    loadLibrary();
}
Wayland_Loader::~Wayland_Loader()
{
    if (m_display && m_display_disconnect)
    {
        m_display_disconnect(m_display);
        m_display = nullptr;
    }
    m_registry = nullptr;
}
int Wayland_Loader::loadLibrary(bool force)
{
    int ret = Global_Loader::instance()->loadLibrary(
        {Global_Loader::defaultPath_wayland_client,
         "libwayland-client.so.0", "libwayland-client.so"},
        {
            {reinterpret_cast<void **>(&m_display_connect),                     {"wl_display_connect"}},
            {reinterpret_cast<void **>(&m_display_disconnect),                  {"wl_display_disconnect"}},
            {reinterpret_cast<void **>(&m_display_roundtrip),                   {"wl_display_roundtrip"}},
            {reinterpret_cast<void **>(&m_display_dispatch),                    {"wl_display_dispatch"}},
            {reinterpret_cast<void **>(&m_display_flush),                       {"wl_display_flush"}},
            {reinterpret_cast<void **>(&m_proxy_marshal_constructor_versioned), {"wl_proxy_marshal_constructor_versioned"}},
            {reinterpret_cast<void **>(&m_proxy_marshal),                       {"wl_proxy_marshal"}},
            {reinterpret_cast<void **>(&m_proxy_add_listener),                  {"wl_proxy_add_listener"}},
            {reinterpret_cast<void **>(&m_proxy_get_version),                   {"wl_proxy_get_version"}},
            {reinterpret_cast<void **>(&m_proxy_destroy),                       {"wl_proxy_destroy"}},
            {reinterpret_cast<void **>(&m_proxy_wrapper_destroy),               {"wl_proxy_wrapper_destroy"}},
            {reinterpret_cast<void **>(const_cast<wl_interface **>(&m_wl_registry_interface)), {"wl_registry_interface"}}
        },
        "libwayland-client", force);
    if (ret < 0)
    {
        return ret;
    }
    if (!m_display_connect
        || !m_proxy_marshal_constructor_versioned
        || !m_proxy_marshal
        || !m_proxy_add_listener
        || !m_wl_registry_interface)
    {
        return -1;
    }
    m_display = m_display_connect(nullptr);
    if (!m_display)
    {
        return -1;
    }
    m_registry = get_registry_for(m_display);
    if (m_registry && m_display_roundtrip)
    {
        m_display_roundtrip(m_display);
    }
    return 0;
}
bool Wayland_Loader::isLoaded() const
{
    return m_display != nullptr;
}
P_Version Wayland_Loader::loader_version()
{
    return P_Version{0, 0, 1};
}
wl_display *Wayland_Loader::display() const
{
    return m_display;
}
wl_registry *Wayland_Loader::get_registry()
{
    return m_registry;
}
wl_registry *Wayland_Loader::get_registry_for(wl_display *d)
{
    if (!m_proxy_marshal_constructor_versioned || !d || !m_wl_registry_interface)
    {
        return nullptr;
    }
    wl_proxy *display_proxy = reinterpret_cast<wl_proxy *>(d);
    uint32_t ver = m_proxy_get_version ? m_proxy_get_version(display_proxy) : 1;
    wl_proxy *registry_proxy = m_proxy_marshal_constructor_versioned(
        display_proxy,
        EASYDESKTOP_WL_DISPLAY_GET_REGISTRY,
        m_wl_registry_interface,
        ver,
        nullptr);
    return reinterpret_cast<wl_registry *>(registry_proxy);
}
void Wayland_Loader::registry_add_listener(wl_registry *r,
                                            void (*cb)(void *, wl_registry *, uint32_t, const char *, uint32_t),
                                            void *data)
{
    if (!m_proxy_add_listener || !r)
    {
        return;
    }
    EasyDesktop_wl_registry_listener l;
    l.global = cb;
    l.global_remove = nullptr;
    registry_add_listener_correct(r, &l, data);
}
int Wayland_Loader::registry_add_listener_correct(wl_registry *r,
                                                  const EasyDesktop_wl_registry_listener *listener,
                                                  void *data)
{
    if (!m_proxy_add_listener || !r || !listener)
    {
        return -1;
    }
    wl_proxy *proxy = reinterpret_cast<wl_proxy *>(r);
    void (**listener_array)(void) = reinterpret_cast<void (**)(void)>(
        const_cast<EasyDesktop_wl_registry_listener *>(listener));
    return m_proxy_add_listener(proxy, listener_array, data);
}
int Wayland_Loader::layer_surface_add_listener(wl_proxy *layer_surface,
                                               const EasyDesktop_zwlr_layer_surface_v1_listener *listener,
                                               void *data)
{
    if (!m_proxy_add_listener || !layer_surface || !listener)
    {
        return -1;
    }
    void (**listener_array)(void) = reinterpret_cast<void (**)(void)>(
        const_cast<EasyDesktop_zwlr_layer_surface_v1_listener *>(listener));
    return m_proxy_add_listener(layer_surface, listener_array, data);
}
void *Wayland_Loader::registry_bind(wl_registry *r, uint32_t name, const void *iface, uint32_t version)
{
    if (!m_proxy_marshal_constructor_versioned || !r || !iface)
    {
        return nullptr;
    }
    const wl_interface *wl_iface = static_cast<const wl_interface *>(iface);
    wl_proxy *registry_proxy = reinterpret_cast<wl_proxy *>(r);
    wl_proxy *bound_proxy = m_proxy_marshal_constructor_versioned(
        registry_proxy,
        EASYDESKTOP_WL_REGISTRY_BIND,
        wl_iface,
        version,
        name,
        wl_iface->name,
        version,
        nullptr);
    return bound_proxy;
}
wl_proxy *Wayland_Loader::proxy_marshal_flags(wl_proxy *proxy, uint32_t opcode,
                                              const void *iface, uint32_t version,
                                              uint32_t flags, ...)
{
    (void) proxy;
    (void) opcode;
    (void) iface;
    (void) version;
    (void) flags;
    return nullptr;
}
uint32_t Wayland_Loader::proxy_get_version(wl_proxy *proxy)
{
    return m_proxy_get_version ? m_proxy_get_version(proxy) : 0;
}
void Wayland_Loader::proxy_destroy(wl_proxy *proxy)
{
    if (m_proxy_destroy && proxy)
    {
        m_proxy_destroy(proxy);
    }
}
void Wayland_Loader::proxy_wrapper_destroy(wl_proxy *proxy)
{
    if (m_proxy_wrapper_destroy && proxy)
    {
        m_proxy_wrapper_destroy(proxy);
    }
}
int Wayland_Loader::display_roundtrip(wl_display *d)
{
    return m_display_roundtrip ? m_display_roundtrip(d) : -1;
}
int Wayland_Loader::display_dispatch(wl_display *d)
{
    return m_display_dispatch ? m_display_dispatch(d) : -1;
}
void Wayland_Loader::display_flush(wl_display *d)
{
    if (m_display_flush)
    {
        m_display_flush(d);
    }
}
wl_proxy *Wayland_Loader::layer_shell_get_layer_surface(wl_proxy *layer_shell,
                                                        wl_surface *surface,
                                                        wl_output *output,
                                                        uint32_t layer,
                                                        const char *name_space)
{
    if (!m_proxy_marshal_constructor_versioned || !layer_shell || !surface || !name_space)
    {
        return nullptr;
    }
    uint32_t ver = m_proxy_get_version ? m_proxy_get_version(layer_shell) : 1;
    return m_proxy_marshal_constructor_versioned(
        layer_shell,
        0,
        &zwlr_layer_surface_v1_interface,
        ver,
        surface,
        output,
        layer,
        name_space);
}
void Wayland_Loader::layer_surface_set_size(wl_proxy *layer_surface, uint32_t width, uint32_t height)
{
    if (!m_proxy_marshal || !layer_surface)
    {
        return;
    }
    m_proxy_marshal(layer_surface, 0, width, height);
}
void Wayland_Loader::layer_surface_set_anchor(wl_proxy *layer_surface, uint32_t anchor)
{
    if (!m_proxy_marshal || !layer_surface)
    {
        return;
    }
    m_proxy_marshal(layer_surface, 1, anchor);
}
void Wayland_Loader::layer_surface_set_exclusive_zone(wl_proxy *layer_surface, int32_t zone)
{
    if (!m_proxy_marshal || !layer_surface)
    {
        return;
    }
    m_proxy_marshal(layer_surface, 2, zone);
}
void Wayland_Loader::layer_surface_set_keyboard_interactivity(wl_proxy *layer_surface, uint32_t mode)
{
    if (!m_proxy_marshal || !layer_surface)
    {
        return;
    }
    m_proxy_marshal(layer_surface, 4, mode);
}
void Wayland_Loader::layer_surface_ack_configure(wl_proxy *layer_surface, uint32_t serial)
{
    if (!m_proxy_marshal || !layer_surface)
    {
        return;
    }
    m_proxy_marshal(layer_surface, 6, serial);
}
void Wayland_Loader::surface_commit(wl_surface *surface)
{
    if (!m_proxy_marshal || !surface)
    {
        return;
    }
    wl_proxy *proxy = reinterpret_cast<wl_proxy *>(surface);
    m_proxy_marshal(proxy, EASYDESKTOP_WL_SURFACE_COMMIT);
}
