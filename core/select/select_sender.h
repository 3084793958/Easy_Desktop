#ifndef SELECT_SENDER_H
#define SELECT_SENDER_H

#include "core/select/select_container.h"
#include <QObject>
#include <QList>
#include <atomic>
#include <mutex>

class Basic_Widget;

class Select_Sender : public QObject
{
    Q_OBJECT
public:
    explicit Select_Sender();
    static Select_Sender *instance();
    static void cleanup();
    Select_Sender(const Select_Sender &) = delete;
    Select_Sender &operator=(const Select_Sender &) = delete;

    void Send_Sig(Basic_Widget *sender, Signal signal, QVariant data);
    void Register_Selected(Basic_Widget *widget);
    void Unregister_Selected(Basic_Widget *widget);
    void Clear_Selected();
    QList<Basic_Widget *> Get_Selected_List();

    static std::atomic<Select_Sender *> m_instance;
    static std::mutex m_mutex;
private:
    QList<Basic_Widget *> selected_list;
};

#endif // SELECT_SENDER_H
