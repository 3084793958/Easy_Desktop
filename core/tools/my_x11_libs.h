#ifndef MY_X11_LIBS_H
#define MY_X11_LIBS_H

#include <functional>

//armhf默认不携带pid
#include <sys/types.h>

using Window = unsigned long;

struct _XRectangle;
typedef struct _XRectangle XRectangle;

class QWidget;
class QPixmap;
class QRect;
class QString;
class QSize;
class QByteArray;

struct My_X11_Libs
{
public:
    static Window WinId;

    /// X11 是否真正可用(库已加载且非 XWayland)
    static bool isAvailable();

    static void X11_Raise();

    // ---- 窗口属性/状态(转发到 X11_Loader) ----
    static bool isWindowValid(Window window);
    static bool getWindowPropertyRaw(Window window, const QString &propertyName,
                                     unsigned long reqType, QByteArray &data,
                                     unsigned long *actualType = nullptr,
                                     int *actualFormat = nullptr);

    static QString get_window_class(Window window);
    static pid_t get_window_pid(Window window);
    static void focus_and_change_Window(Window &window);

    static QWidget *Merge_Window(Window &window, QWidget *Container);
    static void Break_Window(Window &window, QWidget *targetWidget, QWidget *Container);

    static void set_RectangularShape(Window &window, int radius, QSize size);
    static void clear_RectangularShape(Window &window);
    static void intersect_Region(Window &window, const XRectangle *rects, int count);

    static void selectWindowFromUser(std::function<void(bool, Window)> callback);

    static void Move_To_Workspace(int &human_index, bool &workspace_donotshow, QWidget *m_this, QRect &screen_geometry);

    static void set_As_Desktop(QWidget *m_this);

    static QPixmap grabWindow(Window window, int x = 0, int y = 0, int w = -1, int h = -1);
};

#endif // MY_X11_LIBS_H
