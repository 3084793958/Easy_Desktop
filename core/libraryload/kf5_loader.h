#ifndef KF5_LOADER_H
#define KF5_LOADER_H

#include <QRegion>

#include <atomic>
#include <mutex>

#include "interfaces/loader/kf5_loader_interface.h"

class KF5_Loader : public KF5_Loader_Interface
{
public:
    static KF5_Loader *instance();
    static void cleanup();
    KF5_Loader(const KF5_Loader &) = delete;
    KF5_Loader &operator=(const KF5_Loader &) = delete;


    bool isBlurAvailable() const override;
    void enableBlurBehind(WId window, bool enable, const QRegion &region = QRegion()) override;//直接抠include

    int loadLibrary(bool force = false) override;
    bool isLoaded() const override;
    P_Version loader_version() override;
private:
    explicit KF5_Loader();
    ~KF5_Loader() override;

    typedef bool (*IsEffectAvailableFunc)(int effect);
    typedef void (*EnableBlurBehindFunc)(unsigned long window, bool enable, const QRegion &region);

    IsEffectAvailableFunc   m_isAvailable = nullptr;
    EnableBlurBehindFunc    m_enableBlur = nullptr;

    static std::atomic<KF5_Loader *> m_instance;
    static std::mutex m_mutex;
};

#endif // KF5_LOADER_H
