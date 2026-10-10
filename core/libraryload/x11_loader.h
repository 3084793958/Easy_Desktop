#ifndef X11_LOADER_H
#define X11_LOADER_H

#include <QObject>
#include <QString>
#include <QWidget>
#include <QPixmap>
#include <QRect>
#include <QSize>
#include <functional>
#include <atomic>
#include <mutex>

class QSocketNotifier;
class QTimer;
class X11_LoaderPrivate;

#include "interfaces/loader/x11_loader_interface.h"

class X11_Loader : public QObject, public X11_Loader_Interface
{
public:
    static X11_Loader *instance();
    static void cleanup();

    int loadLibrary(bool force = false) override;
    bool isLoaded() const override;
    P_Version loader_version() override;

    // 高层封装接口
    QString getWindowPropertyString(unsigned long id, const QString &propertyName,
                                    unsigned long type = 31UL) const override; // 31UL = XA_STRING
    bool getWindowPropertyRaw(unsigned long window, const QString &propertyName,
                              unsigned long reqType, QByteArray &data,
                              unsigned long *actualType = nullptr,
                              int *actualFormat = nullptr) const override;
    QString getAtomName(unsigned long atom) const override;
    pid_t getWindowPid(unsigned long window) override;
    bool isWindowValid(unsigned long id) const override;
    void raiseWindow(unsigned long window) override;
    void lowerWindow(unsigned long window) override;
    void setInputFocus(unsigned long window) override;
    void flush() override;
    QWidget* mergeWindow(unsigned long window, QWidget *container) override;
    void breakWindow(unsigned long window, QWidget *targetWidget, QWidget *container) override;
    void setRectangularShape(unsigned long window, int radius, QSize size) override;
    void clearRectangularShape(unsigned long window) override;
    void intersectRegion(unsigned long window, const XRectangle *rects, int count) override;
    void selectWindowFromUser(std::function<void(bool, unsigned long)> callback) override;
    void moveToWorkspace(int &human_index, bool &workspace_donotshow, QWidget *widget, QRect &screen_geometry) override;
    void setAsDesktop(QWidget *widget) override;
    QPixmap grabWindow(unsigned long window, int x = 0, int y = 0, int w = -1, int h = -1) override;
    unsigned long rootWindow(int screen = -1) const override;
    int defaultScreen() const override;
    int connectionNumber() const override;

private:
    explicit X11_Loader(QObject *parent = nullptr);
    ~X11_Loader() override;

    X11_LoaderPrivate *d;

    static std::atomic<X11_Loader *> m_instance;
    static std::mutex m_mutex;
};

#endif // X11_LOADER_H
