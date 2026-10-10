#include "keyscan.h"
#include <QCursor>
#include <QTimer>
#include <QEventLoop>
#include <chrono>
#include <cmath>

keyScan::keyScan(QObject *parent)
    : QThread(parent)
{}
keyScan::~keyScan()
{
    requestInterruption();
    quit();
    wait();

    if (m_timer)
    {
        m_timer->deleteLater();
        m_timer = nullptr;
    }
}
void keyScan::call_move(int mouse_x, int mouse_y)
{
    static int last_mouse_x = 0;
    static int last_mouse_y = 0;
    static qint64 last_time = 0;

    if (std::abs(last_mouse_x - mouse_x) + std::abs(last_mouse_y - mouse_y) < 5)
    {
        return;
    }

    auto now = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    if (now - last_time <= signal_delta_time)
    {
        return;
    }

    last_mouse_x = mouse_x;
    last_mouse_y = mouse_y;
    last_time = now;

    emit mouse_move(mouse_x, mouse_y);
}
void keyScan::m_start()
{
    if (m_timer)
    {
        QMetaObject::invokeMethod(m_timer, "start", Qt::QueuedConnection);
    }
}
void keyScan::m_stop()
{
    if (m_timer)
    {
        QMetaObject::invokeMethod(m_timer, "stop", Qt::QueuedConnection);
    }
}
bool keyScan::m_isRunning()
{
    if (m_timer)
    {
        return m_timer->isActive();
    }
    return false;
}
void keyScan::run()
{
    if (!m_timer)
    {
        m_timer = new QTimer;
    }
    m_timer->setInterval(signal_delta_time / 2);

    QEventLoop loop;
    connect(this, &QThread::finished, &loop, &QEventLoop::quit);

    bool moving = false;
    QPoint lastPos = QCursor::pos();
    qint64 lastMoveTime = 0;
    qint64 lastEmitTime = 0;

    QObject::connect(m_timer, &QTimer::timeout, [&]()
    {
        QPoint pos = QCursor::pos();
        int dx = pos.x() - lastPos.x();
        int dy = pos.y() - lastPos.y();
        auto now = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();

        if (std::abs(dx) + std::abs(dy) < 5)
        {
            if (moving && (now - lastMoveTime > 300))
            {
                moving = false;
                m_timer->setInterval(100);
            }
            return;
        }

        if (!moving)
        {
            moving = true;
            m_timer->setInterval(signal_delta_time / 2);
        }
        lastMoveTime = now;
        lastPos = pos;

        if (now - lastEmitTime >= signal_delta_time)
        {
            lastEmitTime = now;
            emit mouse_move(pos.x(), pos.y());
        }
    });

    m_timer->start();
    loop.exec();
}
