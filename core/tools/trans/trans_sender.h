#ifndef TRANS_SENDER_H
#define TRANS_SENDER_H

#include "trans_action.h"
#include <atomic>
#include <mutex>

class Trans_Sender : public QObject
{
    Q_OBJECT
public:
    explicit Trans_Sender();
    static void Trans_All();

    static Trans_Sender *instance();
    static void cleanup();
    Trans_Sender(const Trans_Sender &) = delete;
    Trans_Sender &operator=(const Trans_Sender &) = delete;

    static std::atomic<Trans_Sender *> m_instance;
    static std::mutex m_mutex;

    static bool save_from_button;//临时借用一下
signals:
    void Trans_sig();
};

#endif // TRANS_SENDER_H
