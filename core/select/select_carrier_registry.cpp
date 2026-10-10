#include "core/select/select_carrier_registry.h"
#include "core/select/select_container.h"

std::atomic<Carrier_Registry *> Carrier_Registry::m_instance{nullptr};
std::mutex Carrier_Registry::m_mutex;

Carrier_Registry *Carrier_Registry::instance()
{
    auto *tmp = m_instance.load(std::memory_order_acquire);
    if (!tmp)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.load(std::memory_order_relaxed);
        if (!tmp)
        {
            tmp = new Carrier_Registry();
            m_instance.store(tmp, std::memory_order_release);
        }
    }
    return tmp;
}
void Carrier_Registry::cleanup()
{
    Carrier_Registry *tmp = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.exchange(nullptr, std::memory_order_acq_rel);
    }
    if (tmp)
    {
        delete tmp;
    }
}
Carrier_Registry::Carrier_Registry()
{}
int Carrier_Registry::Register(Container *carrier)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    int id = next_id++;
    map.insert(id, carrier);
    return id;
}
void Carrier_Registry::Unregister(int id)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    map.remove(id);
}
Container *Carrier_Registry::Get(int id)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return map.value(id, nullptr);
}
QList<Container *> Carrier_Registry::GetAll()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return map.values();
}
void Carrier_Registry::setDesktopPtr(Container *ptr)
{
    if (!map.contains(-1))
    {
        map.insert(-1, ptr);
    }
    else
    {
        map.remove(-1);
        map.insert(-1, ptr);
    }
}
