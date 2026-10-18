#include "qsvg_loader.h"
#include "global_loader.h"
#include <QFileInfo>

std::atomic<QSvg_Loader *> QSvg_Loader::m_instance{nullptr};
std::mutex QSvg_Loader::m_mutex;

QSvg_Loader *QSvg_Loader::instance()
{
    auto *tmp = m_instance.load(std::memory_order_acquire);
    if (!tmp)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.load(std::memory_order_relaxed);
        if (!tmp)
        {
            tmp = new QSvg_Loader();
            m_instance.store(tmp, std::memory_order_release);
        }
    }
    return tmp;
}
void QSvg_Loader::cleanup()
{
    QSvg_Loader *tmp = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.exchange(nullptr, std::memory_order_acq_rel);
    }
    if (tmp)
    {
        delete tmp;
    }
}


QSvg_Loader::QSvg_Loader()
{
    loadLibrary();
}
QSvg_Loader::~QSvg_Loader()
{}
int QSvg_Loader::loadLibrary(bool force)
{
    return Global_Loader::instance()->loadLibrary(
                {Global_Loader::defaultPath_Qt5Svg, "libQt5Svg.so.5", "libQt5Svg.so", "Qt5Svg",
#ifdef USE_PLATFORM_WIN32
        "Qt5Svg.dll",
#endif
        },
                {
                    {reinterpret_cast<void**>(&m_construct),   { "_ZN12QSvgRendererC1ERK7QStringP7QObject" }},
                    {reinterpret_cast<void**>(&m_destruct),    { "_ZN12QSvgRendererD1Ev" }},
                    {reinterpret_cast<void**>(&m_defaultSize), { "_ZNK12QSvgRenderer11defaultSizeEv" }},
                    {reinterpret_cast<void**>(&m_render),      { "_ZN12QSvgRenderer6renderEP8QPainterRK6QRectF" }},
                    {reinterpret_cast<void**>(&m_isValid),     { "_ZNK12QSvgRenderer7isValidEv" }}
                },
                "Qt5Svg",
                force);
}
bool QSvg_Loader::isLoaded() const
{
    return Global_Loader::instance()->isLoaded("Qt5Svg");
}
P_Version QSvg_Loader::loader_version()
{
    return P_Version{0, 0, 1};
}
void *QSvg_Loader::create(const QString &fileName)
{
    if (!m_construct)
    {
        return nullptr;
    }

    if (!QFileInfo::exists(fileName))
    {
        return nullptr;
    }


    void *rawMemory = ::operator new(Global_Loader::size_QSvgRenderer);

    try
    {
        m_construct(rawMemory, fileName, nullptr);
    }
    catch (...)
    {
        ::operator delete(rawMemory);
        return nullptr;
    }

    return rawMemory;
}
void QSvg_Loader::destroy(void *renderer)
{
    if (!renderer)
    {
        return;
    }

    if (m_destruct)
    {
        m_destruct(renderer);
    }

    ::operator delete(renderer);
}
QSize QSvg_Loader::defaultSize(const void *renderer)
{
    if (!renderer || !m_defaultSize)
    {
        return QSize();
    }
    return m_defaultSize(renderer);
}
void QSvg_Loader::render(const void *renderer, QPainter *painter, const QRectF &bounds)
{
    if (!renderer || !painter || !m_render)
    {
        return;
    }
    m_render(renderer, painter, bounds);
}
bool QSvg_Loader::isValid(const void *renderer)
{
    if (!renderer || !m_isValid)
    {
        return false;
    }
    return m_isValid(renderer);
}
