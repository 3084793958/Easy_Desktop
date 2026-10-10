#include "core/select/select_sender.h"
#include "core/basic_widget.h"
#include <QPointer>

std::atomic<Select_Sender *> Select_Sender::m_instance{nullptr};
std::mutex Select_Sender::m_mutex;

Select_Sender *Select_Sender::instance()
{
    auto *tmp = m_instance.load(std::memory_order_acquire);
    if (!tmp)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.load(std::memory_order_relaxed);
        if (!tmp)
        {
            tmp = new Select_Sender();
            m_instance.store(tmp, std::memory_order_release);
        }
    }
    return tmp;
}
void Select_Sender::cleanup()
{
    Select_Sender *tmp = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.exchange(nullptr, std::memory_order_acq_rel);
    }
    if (tmp)
    {
        delete tmp;
    }
}
Select_Sender::Select_Sender()
    :QObject(nullptr)
{}
void Select_Sender::Send_Sig(Basic_Widget *sender, Signal signal, QVariant data)
{
    // 1) 快照选中列表, 避免遍历期间列表被修改
    QList<QPointer<Basic_Widget>> snapshot;
    snapshot.reserve(selected_list.size());
    for (Basic_Widget *w : selected_list)
    {
        snapshot.append(QPointer<Basic_Widget>(w));
    }

    // 2) 过滤出目标 (排除自身, 排除不同父级, 排除已销毁的)
    QList<Basic_Widget *> targets;
    targets.reserve(snapshot.size());
    for (const QPointer<Basic_Widget> &wp : snapshot)
    {
        Basic_Widget *w = wp.data();
        if (w == nullptr)
        {
            continue;
        }
        if (w == sender)
        {
            continue;
        }
        if (w->parent() != sender->parent())
        {
            continue;
        }
        targets.append(w);
    }

    // 3) 遍历快照, 每个 dispatch 前再检查一次存活
    for (Basic_Widget *w : targets)
    {
        if (qobject_cast<Basic_Widget *>(w) == nullptr) // 已销毁
        {
            continue;
        }
        w->dispatch_signal(signal, data);
    }
}
void Select_Sender::Register_Selected(Basic_Widget *widget)
{
    if (!widget)
    {
        return;
    }
    if (!selected_list.contains(widget))
    {
        selected_list.append(widget);
    }
}
void Select_Sender::Unregister_Selected(Basic_Widget *widget)
{
    selected_list.removeOne(widget);
}
void Select_Sender::Clear_Selected()
{
    selected_list.clear();
}
QList<Basic_Widget *> Select_Sender::Get_Selected_List()
{
    return selected_list;
}
