#include "my_wayland_libs.h"
#ifdef USE_PLATFORM_WAYLAND
#include <QWidget>
#include <QWindow>
#include <QGuiApplication>

#if defined(__has_include)
#  if __has_include(<QtGui/private/qplatformnativeinterface.h>)
#    include <QtGui/private/qplatformnativeinterface.h>
#  elif __has_include(<qpa/qplatformnativeinterface.h>)
#    include <qpa/qplatformnativeinterface.h>
#  elif __has_include(<QtGui/5.15.8/QtGui/qpa/qplatformnativeinterface.h>)
#    include <QtGui/5.15.8/QtGui/qpa/qplatformnativeinterface.h>
#  else
#    error "qplatformnativeinterface.h not found. Install qtbase5-private-dev."
#  endif
#else
#  include <qpa/qplatformnativeinterface.h>
#endif

#include "core/libraryload/wayland_loader.h"
#include "core/libraryload/compile_header/wlr_layer_shell_abi.h"
#include "core/libraryload/compile_header/wayland_internal_types.h"

#include <cstring>

namespace
{

struct Layer_Shell_Context
{
    uint32_t name = 0;
    uint32_t version = 0;
    bool found = false;
};

void registry_global_cb(void *data, wl_registry *registry, uint32_t name,
                        const char *interface, uint32_t version)
{
    (void) registry;
    if (!data || !interface)
    {
        return;
    }
    Layer_Shell_Context *ctx = static_cast<Layer_Shell_Context *>(data);
    if (std::strcmp(interface, "zwlr_layer_shell_v1") == 0)
    {
        ctx->name = name;
        ctx->version = version;
        ctx->found = true;
    }
}
void registry_global_remove_cb(void *data, wl_registry *registry, uint32_t name)
{
    (void) data;
    (void) registry;
    (void) name;
}
struct Layer_Surface_Ctx
{
    wl_display *display = nullptr;
    wl_surface *qt_surface = nullptr;
};
void layer_surface_configure_cb(void *data, wl_proxy *layer_surface,
                                uint32_t serial, uint32_t width, uint32_t height)
{
    (void) width;
    (void) height;
    Layer_Surface_Ctx *ctx = static_cast<Layer_Surface_Ctx *>(data);
    auto *loader = Wayland_Loader::instance();
    if (!loader || !ctx)
    {
        return;
    }
    loader->layer_surface_ack_configure(layer_surface, serial);
    if (ctx->qt_surface)
    {
        loader->surface_commit(ctx->qt_surface);
    }
    if (ctx->display)
    {
        loader->display_flush(ctx->display);
    }
}
void layer_surface_closed_cb(void *data, wl_proxy *layer_surface)
{
    (void) data;
    (void) layer_surface;
}

static wl_proxy *g_layer_shell = nullptr;
static wl_proxy *g_layer_surface = nullptr;
static Layer_Surface_Ctx *g_layer_surface_ctx = nullptr;

}

void My_Wayland_Libs::setAsDesktop(QWidget *w)
{
    if (!w)
    {
        return;
    }
    QWindow *window = w->windowHandle();
    if (!window)
    {
        return;
    }
    auto *loader = Wayland_Loader::instance();
    if (!loader || !loader->isLoaded())
    {
        return;
    }
    QPlatformNativeInterface *native = QGuiApplication::platformNativeInterface();
    if (!native)
    {
        return;
    }
    wl_display *display = static_cast<wl_display *>(
        native->nativeResourceForIntegration("display"));
    if (!display)
    {
        return;
    }
    wl_surface *surface = static_cast<wl_surface *>(
        native->nativeResourceForWindow("surface", window));
    if (!surface)
    {
        return;
    }
    wl_registry *registry = loader->get_registry_for(display);
    if (!registry)
    {
        return;
    }
    EasyDesktop_wl_registry_listener reg_listener;
    reg_listener.global = registry_global_cb;
    reg_listener.global_remove = registry_global_remove_cb;
    Layer_Shell_Context reg_ctx;
    loader->registry_add_listener_correct(registry, &reg_listener, &reg_ctx);
    loader->display_roundtrip(display);
    if (!reg_ctx.found)
    {
        return;
    }
    if (!g_layer_shell)
    {
        g_layer_shell = static_cast<wl_proxy *>(
            loader->registry_bind(registry, reg_ctx.name,
                                  &zwlr_layer_shell_v1_interface,
                                  reg_ctx.version));
        if (!g_layer_shell)
        {
            return;
        }
    }
    if (!g_layer_surface)
    {
        g_layer_surface = loader->layer_shell_get_layer_surface(
            g_layer_shell, surface, nullptr,
            ZWLR_LAYER_SHELL_V1_LAYER_BACKGROUND,
            "easy-desktop");
        if (!g_layer_surface)
        {
            return;
        }
        if (!g_layer_surface_ctx)
        {
            g_layer_surface_ctx = new Layer_Surface_Ctx();
            g_layer_surface_ctx->display = display;
            g_layer_surface_ctx->qt_surface = surface;
        }
        EasyDesktop_zwlr_layer_surface_v1_listener ls_listener;
        ls_listener.configure = layer_surface_configure_cb;
        ls_listener.closed = layer_surface_closed_cb;
        loader->layer_surface_add_listener(g_layer_surface, &ls_listener, g_layer_surface_ctx);
        loader->layer_surface_set_anchor(g_layer_surface,
            ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP |
            ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM |
            ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT |
            ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT);
        loader->layer_surface_set_size(g_layer_surface, 0, 0);
        loader->layer_surface_set_exclusive_zone(g_layer_surface, -1);
        loader->layer_surface_set_keyboard_interactivity(g_layer_surface,
            ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_NONE);
    }
    loader->surface_commit(surface);
    loader->display_flush(display);
}
void My_Wayland_Libs::raise()
{
}

#endif // USE_PLATFORM_WAYLAND
