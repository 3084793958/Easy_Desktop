#ifndef GLIB_LOADER_H
#define GLIB_LOADER_H

#include <atomic>
#include <mutex>
#include "interfaces/loader/glib_loader_interface.h"

class Glib_Loader : public Glib_Loader_Interface
{
public:
    static Glib_Loader *instance();
    static void cleanup();
    Glib_Loader(const Glib_Loader &) = delete;
    Glib_Loader &operator=(const Glib_Loader &) = delete;

    int loadLibrary(bool force = false) override;
    bool isLoaded() const override;
    P_Version loader_version() override;

    void g_error_free(GError *error) override;

private:
    explicit Glib_Loader();
    ~Glib_Loader() override;

    typedef void (*GErrorFreeFunc)(GError*);

    GErrorFreeFunc m_error_free = nullptr;

    static std::atomic<Glib_Loader *> m_instance;
    static std::mutex m_mutex;
};

#endif // GLIB_LOADER_H
