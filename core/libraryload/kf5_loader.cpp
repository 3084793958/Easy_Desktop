#include "kf5_loader.h"
#include "global_loader.h"

std::atomic<KF5_Loader *> KF5_Loader::m_instance{nullptr};
std::mutex KF5_Loader::m_mutex;

KF5_Loader *KF5_Loader::instance()
{
    auto *tmp = m_instance.load(std::memory_order_acquire);
    if (!tmp)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.load(std::memory_order_relaxed);
        if (!tmp)
        {
            tmp = new KF5_Loader();
            m_instance.store(tmp, std::memory_order_release);
        }
    }
    return tmp;
}
void KF5_Loader::cleanup()
{
    KF5_Loader *tmp = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.exchange(nullptr, std::memory_order_acq_rel);
    }
    if (tmp)
    {
        delete tmp;
    }
}

KF5_Loader::KF5_Loader()
{
    loadLibrary();
}
KF5_Loader::~KF5_Loader()
{}
QStringList charArrayToQStringList(const char* arr[], int size)
{
    QStringList result;
    for (int i = 0; i < size; ++i)
    {
        result << QString::fromUtf8(arr[i]);
    }
    return result;
}

int KF5_Loader::loadLibrary(bool force)
{
    return Global_Loader::instance()->loadLibrary(
                {Global_Loader::defaultPath_KF5WindowSystem, "KF5WindowSystem"},
                {
                    {reinterpret_cast<void**>(&m_isAvailable), {"_ZN14KWindowEffects17isEffectAvailableENS_6EffectE"}},
                    {reinterpret_cast<void**>(&m_enableBlur), {"_ZN14KWindowEffects16enableBlurBehindEybRK7QRegion"}}
                }, "KF5WindowSystem", force);
}
bool KF5_Loader::isLoaded() const
{
    return Global_Loader::instance()->isLoaded("KF5WindowSystem");
}
P_Version KF5_Loader::loader_version()
{
    return P_Version{0, 0, 1};
}
bool KF5_Loader::isBlurAvailable() const
{
    if (m_isAvailable)
    {
        //根据kwindoweffects.h中的枚举
        return m_isAvailable(7);
    }
    return false;
}
void KF5_Loader::enableBlurBehind(WId window, bool enable, const QRegion &region)
{
    if (m_enableBlur)
    {
        m_enableBlur(static_cast<unsigned long>(window), enable, region);
    }
}
