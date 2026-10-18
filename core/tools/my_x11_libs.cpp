#include "my_x11_libs.h"

#ifdef USE_PLATFORM_WIN32
#  include "my_win_libs.h"
#elif defined(USE_PLATFORM_WAYLAND)
#  include "my_wayland_libs.h"
#elif defined(USE_PLATFORM_X11)
#  include "core/libraryload/x11_loader.h"
#endif

#ifdef USE_PLATFORM_X11

static bool isXWayland()
{
    return !qEnvironmentVariableIsEmpty("WAYLAND_DISPLAY");
}

#include <QByteArray>
#include <QWidget>
#include <QWindow>
#include <QGuiApplication>
#include <QScreen>
#include <QPixmap>
#include <QThread>
#include <QTimer>
#include <QCoreApplication>

Window My_X11_Libs::WinId = 0;

bool My_X11_Libs::isAvailable()
{
    if (!X11_Loader::instance()->isLoaded())
    {
        return false;
    }
    if (isXWayland())
    {
        return false;
    }
    return true;
}
void My_X11_Libs::X11_Raise()
{
    X11_Loader::instance()->raiseWindow(WinId);
}
bool My_X11_Libs::isWindowValid(Window window)
{
    if (!isAvailable())
    {
        return false;
    }
    return X11_Loader::instance()->isWindowValid(window);
}
bool My_X11_Libs::getWindowPropertyRaw(Window window, const QString &propertyName,
                                       unsigned long reqType, QByteArray &data,
                                       unsigned long *actualType, int *actualFormat)
{
    if (!isAvailable())
    {
        return false;
    }
    return X11_Loader::instance()->getWindowPropertyRaw(window, propertyName,
                                                        reqType, data,
                                                        actualType, actualFormat);
}
QString My_X11_Libs::get_window_class(Window window)
{
    if (!isAvailable())
    {
        return QString();
    }
    QByteArray data;
    unsigned long actualType;
    int actualFormat;
    if (!X11_Loader::instance()->getWindowPropertyRaw(window, "_NET_WM_WINDOW_TYPE",
                                                      0UL, data, &actualType, &actualFormat))
    {
        return QString();
    }
    if (actualType != 4UL || actualFormat != 32 || data.isEmpty())
    {
        return QString();
    }
    const uint32_t *atoms = reinterpret_cast<const uint32_t *>(data.constData());
    int atomCount = static_cast<int>(static_cast<unsigned long>(data.size()) / sizeof(uint32_t));
    for (int i = 0; i < atomCount; ++i)
    {
        if (atoms[i] != 0)
        {
            QString name = X11_Loader::instance()->getAtomName(static_cast<unsigned long>(atoms[i]));
            if (!name.isEmpty())
            {
                return name;
            }
        }
    }
    return QString();
}
pid_t My_X11_Libs::get_window_pid(Window window)
{
    if (!isAvailable())
    {
        return -1;
    }
    return X11_Loader::instance()->getWindowPid(window);
}
void My_X11_Libs::focus_and_change_Window(Window &window)
{
    if (!isAvailable())
    {
        window = 0;
        return;
    }
    if (!X11_Loader::instance()->isWindowValid(window))
    {
        window = 0;
        return;
    }
    X11_Loader::instance()->setInputFocus(window);
}
QWidget *My_X11_Libs::Merge_Window(Window &window, QWidget *Container)
{
    if (!isAvailable())
    {
        window = 0;
        return nullptr;
    }
    if (!X11_Loader::instance()->isWindowValid(window))
    {
        window = 0;
        return nullptr;
    }
    return X11_Loader::instance()->mergeWindow(window, Container);
}
void My_X11_Libs::Break_Window(Window &window, QWidget *targetWidget, QWidget *Container)
{
    if (!isAvailable())
    {
        window = 0;
        return;
    }
    if (!targetWidget)
    {
        return;
    }
    X11_Loader::instance()->breakWindow(window, targetWidget, Container);
    window = 0;
}
void My_X11_Libs::set_RectangularShape(Window &window, int radius, QSize size)
{
    if (!isAvailable())
    {
        return;
    }
    X11_Loader::instance()->setRectangularShape(window, radius, size);
}
void My_X11_Libs::clear_RectangularShape(Window &window)
{
    if (!isAvailable())
    {
        return;
    }
    X11_Loader::instance()->clearRectangularShape(window);
}
void My_X11_Libs::intersect_Region(Window &window, const XRectangle *rects, int count)
{
    if (!isAvailable())
    {
        return;
    }
    X11_Loader::instance()->intersectRegion(window, rects, count);
}
void My_X11_Libs::selectWindowFromUser(std::function<void(bool, Window)> callback)
{
    if (!isAvailable())
    {
        if (callback)
        {
            callback(false, 0);
        }
        return;
    }
    X11_Loader::instance()->selectWindowFromUser(callback);
}
void My_X11_Libs::Move_To_Workspace(int &human_index, bool &workspace_donotshow,
                                    QWidget *m_this, QRect &screen_geometry)
{
    if (!isAvailable())
    {
        return;
    }
    X11_Loader::instance()->moveToWorkspace(human_index, workspace_donotshow,
                                            m_this, screen_geometry);
}
void My_X11_Libs::set_As_Desktop(QWidget *m_this)
{
    X11_Loader::instance()->setAsDesktop(m_this);
}
QPixmap My_X11_Libs::grabWindow(Window window, int x, int y, int w, int h)
{
    if (!isAvailable())
    {
        return QPixmap();
    }
    return X11_Loader::instance()->grabWindow(window, x, y, w, h);
}

#elif defined(USE_PLATFORM_WIN32)

#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <QWidget>

Window My_X11_Libs::WinId = 0;

bool My_X11_Libs::isAvailable()
{
    return false;
}
void My_X11_Libs::X11_Raise()
{
    if (WinId != 0)
    {
        My_Win_Libs::raise(reinterpret_cast<void *>(WinId));
        return;
    }
    HWND main_hwnd = nullptr;
    EnumWindows([](HWND h, LPARAM lparam) -> BOOL
    {
        DWORD wpid = 0;
        GetWindowThreadProcessId(h, &wpid);
        if (wpid != GetCurrentProcessId())
        {
            return TRUE;
        }
        if (!IsWindowVisible(h))
        {
            return TRUE;
        }
        HWND *out = reinterpret_cast<HWND *>(lparam);
        if (!*out)
        {
            *out = h;
        }
        else
        {
            RECT r1;
            RECT r2;
            GetWindowRect(*out, &r1);
            GetWindowRect(h, &r2);
            LONG a1 = (r1.right - r1.left) * (r1.bottom - r1.top);
            LONG a2 = (r2.right - r2.left) * (r2.bottom - r2.top);
            if (a2 > a1)
            {
                *out = h;
            }
        }
        return TRUE;
    }, reinterpret_cast<LPARAM>(&main_hwnd));
    My_Win_Libs::raise(reinterpret_cast<void *>(main_hwnd));
}
bool My_X11_Libs::isWindowValid(Window)
{
    return false;
}
bool My_X11_Libs::getWindowPropertyRaw(Window, const QString &, unsigned long, QByteArray &, unsigned long *, int *)
{
    return false;
}
QString My_X11_Libs::get_window_class(Window)
{
    return QString();
}
pid_t My_X11_Libs::get_window_pid(Window)
{
    return -1;
}
void My_X11_Libs::focus_and_change_Window(Window &w)
{
    w = 0;
}
QWidget *My_X11_Libs::Merge_Window(Window &w, QWidget *)
{
    w = 0;
    return nullptr;
}
void My_X11_Libs::Break_Window(Window &w, QWidget *, QWidget *)
{
    w = 0;
}
void My_X11_Libs::set_RectangularShape(Window &, int, QSize)
{
}
void My_X11_Libs::clear_RectangularShape(Window &)
{
}
void My_X11_Libs::intersect_Region(Window &, const XRectangle *, int)
{
}
void My_X11_Libs::selectWindowFromUser(std::function<void(bool, Window)> cb)
{
    if (cb)
    {
        cb(false, 0);
    }
}
void My_X11_Libs::Move_To_Workspace(int &, bool &, QWidget *, QRect &)
{
}
void My_X11_Libs::set_As_Desktop(QWidget *w)
{
    My_Win_Libs::setAsDesktop(w);
}
QPixmap My_X11_Libs::grabWindow(Window, int, int, int, int)
{
    return QPixmap();
}

#elif defined(USE_PLATFORM_WAYLAND)

Window My_X11_Libs::WinId = 0;

bool My_X11_Libs::isAvailable()
{
    return false;
}
void My_X11_Libs::X11_Raise()
{
    My_Wayland_Libs::raise();
}
bool My_X11_Libs::isWindowValid(Window)
{
    return false;
}
bool My_X11_Libs::getWindowPropertyRaw(Window, const QString &, unsigned long, QByteArray &, unsigned long *, int *)
{
    return false;
}
QString My_X11_Libs::get_window_class(Window)
{
    return QString();
}
pid_t My_X11_Libs::get_window_pid(Window)
{
    return -1;
}
void My_X11_Libs::focus_and_change_Window(Window &w)
{
    w = 0;
}
QWidget *My_X11_Libs::Merge_Window(Window &w, QWidget *)
{
    w = 0;
    return nullptr;
}
void My_X11_Libs::Break_Window(Window &w, QWidget *, QWidget *)
{
    w = 0;
}
void My_X11_Libs::set_RectangularShape(Window &, int, QSize)
{
}
void My_X11_Libs::clear_RectangularShape(Window &)
{
}
void My_X11_Libs::intersect_Region(Window &, const XRectangle *, int)
{
}
void My_X11_Libs::selectWindowFromUser(std::function<void(bool, Window)> cb)
{
    if (cb)
    {
        cb(false, 0);
    }
}
void My_X11_Libs::Move_To_Workspace(int &, bool &, QWidget *, QRect &)
{
}
void My_X11_Libs::set_As_Desktop(QWidget *w)
{
    My_Wayland_Libs::setAsDesktop(w);
}
QPixmap My_X11_Libs::grabWindow(Window, int, int, int, int)
{
    return QPixmap();
}

#endif // USE_PLATFORM_X11
