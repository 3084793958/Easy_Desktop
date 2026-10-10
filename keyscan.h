#ifndef KEYSCAN_H
#define KEYSCAN_H

#include <QThread>

class QTimer;

class keyScan : public QThread
{
    Q_OBJECT
public:
    explicit keyScan(QObject *parent = nullptr);
    virtual ~keyScan() override;
    void call_move(int mouse_x, int mouse_y);
    int signal_delta_time = 20;
    void m_start();
    void m_stop();
    bool m_isRunning();

signals:
    void mouse_move(int mouse_x, int mouse_y);

protected:
    void run() override;

private:
    QTimer *m_timer = nullptr;
};

#endif // KEYSCAN_H
