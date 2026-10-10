#ifndef RSVG_LOADER_H
#define RSVG_LOADER_H

#include <atomic>
#include <mutex>

#include "interfaces/loader/rsvg_loader_interface.h"

class Rsvg_Loader : public Rsvg_Loader_Interface
{
public:
    static Rsvg_Loader *instance();
    static void cleanup();

    int loadLibrary(bool force = false) override;
    bool isLoaded() const override;
    P_Version loader_version() override;

    RsvgHandle *rsvg_handle_new_from_file(const char *file_name, GError **error) override;
    void rsvg_handle_get_dimensions(RsvgHandle *handle, RsvgDimensionData *dimension_data) override;
    void rsvg_handle_render_cairo(RsvgHandle *handle, cairo_t *cr) override;
    void g_object_unref(void *object) override;//GLib函数

private:
    explicit Rsvg_Loader();
    ~Rsvg_Loader() override;


    typedef RsvgHandle* (*RsvgHandleNewFromFileFunc)(const char *, GError **);
    typedef void (*RsvgHandleGetDimensionsFunc)(RsvgHandle *, RsvgDimensionData *);
    typedef void (*RsvgHandleRenderCairoFunc)(RsvgHandle *, cairo_t *);
    typedef void (*GObjectUnrefFunc)(void *);


    RsvgHandleNewFromFileFunc     m_rsvg_handle_new_from_file = nullptr;
    RsvgHandleGetDimensionsFunc   m_rsvg_handle_get_dimensions = nullptr;
    RsvgHandleRenderCairoFunc     m_rsvg_handle_render_cairo = nullptr;
    GObjectUnrefFunc              m_g_object_unref = nullptr;

    static std::atomic<Rsvg_Loader *> m_instance;
    static std::mutex m_mutex;
};

#endif // RSVG_LOADER_H
