#ifndef WAYLAND_LOADER_H
#define WAYLAND_LOADER_H

#include "interfaces/loader/wayland_loader_interface.h"
#include "core/libraryload/compile_header/wayland_internal_types.h"
#include "core/libraryload/compile_header/wlr_layer_shell_abi.h"

#include <atomic>
#include <mutex>
#include <cstdint>

struct EasyDesktop_wl_registry_listener
{
    void (*global)(void *data, wl_registry *registry, uint32_t name,
                   const char *interface, uint32_t version);
    void (*global_remove)(void *data, wl_registry *registry, uint32_t name);
};

class Wayland_Loader : public Wayland_Loader_Interface
{
public:
    static Wayland_Loader *instance();
    static void cleanup();
    Wayland_Loader(const Wayland_Loader &) = delete;
    Wayland_Loader &operator=(const Wayland_Loader &) = delete;

    P_Version loader_version() override;
    int loadLibrary(bool force = false) override;
    bool isLoaded() const override;

    wl_display *display() const override;
    wl_registry *get_registry() override;
    void registry_add_listener(wl_registry *r,
                                void (*cb)(void *, wl_registry *, uint32_t, const char *, uint32_t),
                                void *data) override;
    void *registry_bind(wl_registry *r, uint32_t name,
                        const void *iface, uint32_t version) override;

    wl_proxy *proxy_marshal_flags(wl_proxy *proxy, uint32_t opcode,
                                  const void *iface, uint32_t version,
                                  uint32_t flags, ...) override;
    uint32_t proxy_get_version(wl_proxy *proxy) override;
    void proxy_destroy(wl_proxy *proxy) override;

    int display_roundtrip(wl_display *d) override;
    int display_dispatch(wl_display *d) override;
    void display_flush(wl_display *d) override;

    wl_registry *get_registry_for(wl_display *d);
    int registry_add_listener_correct(wl_registry *r,
                                      const EasyDesktop_wl_registry_listener *listener,
                                      void *data);
    int layer_surface_add_listener(wl_proxy *layer_surface,
                                   const EasyDesktop_zwlr_layer_surface_v1_listener *listener,
                                   void *data);

    wl_proxy *layer_shell_get_layer_surface(wl_proxy *layer_shell,
                                            wl_surface *surface,
                                            wl_output *output,
                                            uint32_t layer,
                                            const char *name_space);
    void layer_surface_set_size(wl_proxy *layer_surface, uint32_t width, uint32_t height);
    void layer_surface_set_anchor(wl_proxy *layer_surface, uint32_t anchor);
    void layer_surface_set_exclusive_zone(wl_proxy *layer_surface, int32_t zone);
    void layer_surface_set_keyboard_interactivity(wl_proxy *layer_surface, uint32_t mode);
    void layer_surface_ack_configure(wl_proxy *layer_surface, uint32_t serial);
    void surface_commit(wl_surface *surface);
    void proxy_wrapper_destroy(wl_proxy *proxy);

private:
    explicit Wayland_Loader();
    ~Wayland_Loader() override;

    typedef wl_display *(*DisplayConnectFunc)(const char *);
    typedef void        (*DisplayDisconnectFunc)(wl_display *);
    typedef int         (*DisplayRoundtripFunc)(wl_display *);
    typedef int         (*DisplayDispatchFunc)(wl_display *);
    typedef void        (*DisplayFlushFunc)(wl_display *);
    typedef wl_proxy *  (*ProxyMarshalConstructorVersionedFunc)(wl_proxy *, uint32_t, const wl_interface *, uint32_t, ...);
    typedef void        (*ProxyMarshalFunc)(wl_proxy *, uint32_t, ...);
    typedef int         (*ProxyAddListenerFunc)(wl_proxy *, void (**)(void), void *);
    typedef uint32_t    (*ProxyGetVersionFunc)(wl_proxy *);
    typedef void        (*ProxyDestroyFunc)(wl_proxy *);
    typedef void        (*ProxyWrapperDestroyFunc)(wl_proxy *);

    DisplayConnectFunc                    m_display_connect = nullptr;
    DisplayDisconnectFunc                 m_display_disconnect = nullptr;
    DisplayRoundtripFunc                  m_display_roundtrip = nullptr;
    DisplayDispatchFunc                   m_display_dispatch = nullptr;
    DisplayFlushFunc                      m_display_flush = nullptr;
    ProxyMarshalConstructorVersionedFunc  m_proxy_marshal_constructor_versioned = nullptr;
    ProxyMarshalFunc                      m_proxy_marshal = nullptr;
    ProxyAddListenerFunc                  m_proxy_add_listener = nullptr;
    ProxyGetVersionFunc                   m_proxy_get_version = nullptr;
    ProxyDestroyFunc                      m_proxy_destroy = nullptr;
    ProxyWrapperDestroyFunc               m_proxy_wrapper_destroy = nullptr;

    const wl_interface *m_wl_registry_interface = nullptr;

    wl_display  *m_display = nullptr;
    wl_registry *m_registry = nullptr;

    static std::atomic<Wayland_Loader *> m_instance;
    static std::mutex m_mutex;
};

#endif // WAYLAND_LOADER_H
