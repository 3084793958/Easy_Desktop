#include "my_x11_libs.h"
#include "core/libraryload/x11_loader.h"

#include <QWidget>
#include <QWindow>
#include <QGuiApplication>
#include <QScreen>
#include <QPixmap>
#include <QThread>
#include <QTimer>
#include <QCoreApplication>

Window My_X11_Libs::WinId = 0;

void My_X11_Libs::X11_Raise()
{
    X11_Loader::instance()->raiseWindow(WinId);
}
QString My_X11_Libs::get_window_class(Window window)
{
    QByteArray data;
    unsigned long actualType;
    int actualFormat;

    if (!X11_Loader::instance()->getWindowPropertyRaw(window, "_NET_WM_WINDOW_TYPE", 0UL, data, &actualType, &actualFormat))
    {
        return QString();
    }

    // 检查实际类型是否为 XA_ATOM (4) 且格式为 32 位
    if (actualType != 4UL || actualFormat != 32 || data.isEmpty())
    {
        return QString();
    }

    // 按 32 位无符号整数解析
    const uint32_t *atoms = reinterpret_cast<const uint32_t*>(data.constData());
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
    return X11_Loader::instance()->getWindowPid(window);
}
void My_X11_Libs::focus_and_change_Window(Window &window)
{
    if (!X11_Loader::instance()->isWindowValid(window))
    {
        window = 0;
        return;
    }
    X11_Loader::instance()->setInputFocus(window);
}
QWidget *My_X11_Libs::Merge_Window(Window &window, QWidget *Container)
{
    if (!X11_Loader::instance()->isWindowValid(window))
    {
        window = 0;
        return nullptr;
    }
    return X11_Loader::instance()->mergeWindow(window, Container);
}
void My_X11_Libs::Break_Window(Window &window, QWidget *targetWidget, QWidget *Container)
{
    if (!targetWidget)
    {
        return;
    }
    X11_Loader::instance()->breakWindow(window, targetWidget, Container);
    window = 0;
}
void My_X11_Libs::set_RectangularShape(Window &window, int radius, QSize size)
{
    X11_Loader::instance()->setRectangularShape(window, radius, size);
}
void My_X11_Libs::clear_RectangularShape(Window &window)
{
    X11_Loader::instance()->clearRectangularShape(window);
}
void My_X11_Libs::intersect_Region(Window &window, const XRectangle *rects, int count)
{
    X11_Loader::instance()->intersectRegion(window, rects, count);
}
void My_X11_Libs::selectWindowFromUser(std::function<void(bool, Window)> callback)
{
    X11_Loader::instance()->selectWindowFromUser(callback);
}
void My_X11_Libs::Move_To_Workspace(int &human_index, bool &workspace_donotshow, QWidget *m_this, QRect &screen_geometry)
{
    X11_Loader::instance()->moveToWorkspace(human_index, workspace_donotshow, m_this, screen_geometry);
}
void My_X11_Libs::set_As_Desktop(QWidget *m_this)
{
    X11_Loader::instance()->setAsDesktop(m_this);
}
QPixmap My_X11_Libs::grabWindow(Window window, int x, int y, int w, int h)
{
    return X11_Loader::instance()->grabWindow(window, x, y, w, h);
}
