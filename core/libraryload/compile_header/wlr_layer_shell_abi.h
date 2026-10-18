#ifndef WLR_LAYER_SHELL_ABI_H
#define WLR_LAYER_SHELL_ABI_H

#include "wayland_internal_types.h"

extern "C"
{

#define ZWLR_LAYER_SHELL_V1_LAYER_BACKGROUND     0
#define ZWLR_LAYER_SHELL_V1_LAYER_BOTTOM         1
#define ZWLR_LAYER_SHELL_V1_LAYER_TOP            2
#define ZWLR_LAYER_SHELL_V1_LAYER_OVERLAY        3

#define ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP         1
#define ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM      2
#define ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT        4
#define ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT       8

#define ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_NONE      0
#define ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_EXCLUSIVE 1

extern const struct wl_interface zwlr_layer_shell_v1_interface;
extern const struct wl_interface zwlr_layer_surface_v1_interface;

}

struct EasyDesktop_zwlr_layer_surface_v1_listener
{
    void (*configure)(void *data, wl_proxy *surface, uint32_t serial,
                      uint32_t width, uint32_t height);
    void (*closed)(void *data, wl_proxy *surface);
};

#endif // WLR_LAYER_SHELL_ABI_H
