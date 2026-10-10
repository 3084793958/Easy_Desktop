#ifndef CAIRO_LOADER_H
#define CAIRO_LOADER_H

#include <atomic>
#include <mutex>
#include "interfaces/loader/cairo_loader_interface.h"

class Cairo_Loader : public Cairo_Loader_Interface
{
public:
    static Cairo_Loader *instance();
    static void cleanup();
    Cairo_Loader(const Cairo_Loader &) = delete;
    Cairo_Loader &operator=(const Cairo_Loader &) = delete;

    int loadLibrary(bool force = false) override;
    bool isLoaded() const override;
    P_Version loader_version() override;

    cairo_surface_t* cairo_image_surface_create_for_data(unsigned char *data,
                                                         int format,
                                                         int width,
                                                         int height,
                                                         int stride) override;
    cairo_t* cairo_create(cairo_surface_t *surface) override;
    void cairo_translate(cairo_t *cr, double tx, double ty) override;
    void cairo_scale(cairo_t *cr, double sx, double sy) override;
    void cairo_destroy(cairo_t *cr) override;
    void cairo_surface_destroy(cairo_surface_t *surface) override;
    void cairo_set_matrix(cairo_t *cr,
                              double xx, double yx,
                              double xy, double yy,
                              double x0, double y0) override;

private:
    explicit Cairo_Loader();
    ~Cairo_Loader() override;


    typedef cairo_surface_t* (*CairoImageSurfaceCreateForDataFunc)(unsigned char*, int, int, int, int);
    typedef cairo_t* (*CairoCreateFunc)(cairo_surface_t*);
    typedef void (*CairoTranslateFunc)(cairo_t*, double, double);
    typedef void (*CairoScaleFunc)(cairo_t*, double, double);
    typedef void (*CairoSetMatrixFunc)(cairo_t*, const void*);
    typedef void (*CairoDestroyFunc)(cairo_t*);
    typedef void (*CairoSurfaceDestroyFunc)(cairo_surface_t*);


    CairoImageSurfaceCreateForDataFunc m_image_surface_create_for_data = nullptr;
    CairoCreateFunc                    m_create = nullptr;
    CairoTranslateFunc                 m_translate = nullptr;
    CairoScaleFunc                     m_scale = nullptr;
    CairoSetMatrixFunc                 m_set_matrix = nullptr;
    CairoDestroyFunc                   m_destroy = nullptr;
    CairoSurfaceDestroyFunc            m_surface_destroy = nullptr;

    static std::atomic<Cairo_Loader *> m_instance;
    static std::mutex m_mutex;
};

#endif // CAIRO_LOADER_H
