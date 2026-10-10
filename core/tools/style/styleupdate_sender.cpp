#include "styleupdate_sender.h"

std::atomic<StyleUpdate_Sender *> StyleUpdate_Sender::m_instance{nullptr};
std::mutex StyleUpdate_Sender::m_mutex;

StyleUpdate_Sender *StyleUpdate_Sender::instance()
{
    auto *tmp = m_instance.load(std::memory_order_acquire);
    if (!tmp)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.load(std::memory_order_relaxed);
        if (!tmp)
        {
            tmp = new StyleUpdate_Sender();
            m_instance.store(tmp, std::memory_order_release);
        }
    }
    return tmp;
}
void StyleUpdate_Sender::cleanup()
{
    StyleUpdate_Sender *tmp = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.exchange(nullptr, std::memory_order_acq_rel);
    }
    if (tmp)
    {
        delete tmp;
    }
}

StyleUpdate_Sender::StyleUpdate_Sender()
    :QObject(nullptr)
{}

void StyleUpdate_Sender::StyleUpdate()
{
    emit instance()->StyleUpdate_sig();
}
