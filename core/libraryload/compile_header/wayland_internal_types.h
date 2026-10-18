#ifndef WAYLAND_INTERNAL_TYPES_H
#define WAYLAND_INTERNAL_TYPES_H

#include <cstdint>

// Wayland 最小类型声明（手写，不 include wayland-client.h）
struct wl_display;
struct wl_registry;
struct wl_surface;
struct wl_output;
struct wl_callback;
struct wl_proxy;
struct wl_buffer;
struct wl_shm;
struct wl_seat;
struct wl_pointer;
struct wl_keyboard;

// wl_message / wl_interface 完整定义（供定义协议 interface 时使用）
struct wl_message
{
    const char *name;
    const char *signature;
    const struct wl_interface **types;
};

struct wl_interface
{
    const char *name;
    int version;
    int method_count;
    const struct wl_message *methods;
    int event_count;
    const struct wl_message *events;
};

// wlr-layer-shell
struct zwlr_layer_shell_v1;
struct zwlr_layer_surface_v1;

#endif // WAYLAND_INTERNAL_TYPES_H
