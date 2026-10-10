#ifndef STYLEUPDATE_SENDER_H
#define STYLEUPDATE_SENDER_H

#include <QObject>
#include <atomic>
#include <mutex>

class StyleUpdate_Sender : public QObject
{
    Q_OBJECT
public:
    explicit StyleUpdate_Sender();
    static void StyleUpdate();

    static StyleUpdate_Sender *instance();
    static void cleanup();
    StyleUpdate_Sender(const StyleUpdate_Sender &) = delete;
    StyleUpdate_Sender &operator=(const StyleUpdate_Sender &) = delete;

    static std::atomic<StyleUpdate_Sender *> m_instance;
    static std::mutex m_mutex;
signals:
    void StyleUpdate_sig();
};

#endif // STYLEUPDATE_SENDER_H
