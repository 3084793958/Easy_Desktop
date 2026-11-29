#ifndef SELECT_CARRIER_REGISTRY_H
#define SELECT_CARRIER_REGISTRY_H

#include <QHash>
#include <QList>
#include <atomic>
#include <mutex>

class Container;

class Carrier_Registry
{
public:
    explicit Carrier_Registry();
    static Carrier_Registry *instance();
    static void cleanup();
    Carrier_Registry(const Carrier_Registry &) = delete;
    Carrier_Registry &operator=(const Carrier_Registry &) = delete;

    int  Register(Container *carrier);
    void Unregister(int id);
    Container *Get(int id);
    QList<Container *> GetAll();
    void setDesktopPtr(Container *ptr);
    void Reset();

    static std::atomic<Carrier_Registry *> m_instance;
    static std::mutex m_mutex;
private:
    QHash<int, Container *> map;
    int next_id = 0;
};

#endif // SELECT_CARRIER_REGISTRY_H
