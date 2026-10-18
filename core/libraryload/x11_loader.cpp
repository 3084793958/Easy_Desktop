#include "x11_loader.h"
#include "core/libraryload/global_loader.h"
#include "compile_header/x11_internal_types.h"

#include <QSocketNotifier>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QScreen>
#include <QTimer>
#include <QMetaObject>
#include <cmath>

#include <QWindow>

std::atomic<X11_Loader *> X11_Loader::m_instance{nullptr};
std::mutex X11_Loader::m_mutex;

class X11_LoaderPrivate
{
public:
    X11_LoaderPrivate() = default;
    ~X11_LoaderPrivate();

    typedef Display* (*XOpenDisplayFunc)(const char*);
    typedef int (*XCloseDisplayFunc)(Display*);
    typedef int (*XDefaultScreenFunc)(Display*);
    typedef Window (*XRootWindowFunc)(Display*, int);
    typedef Window (*XDefaultRootWindowFunc)(Display*);
    typedef int (*XConnectionNumberFunc)(Display*);
    typedef Atom (*XInternAtomFunc)(Display*, const char*, int);
    typedef char* (*XGetAtomNameFunc)(Display*, Atom);
    typedef int (*XGetWindowPropertyFunc)(Display*, Window, Atom, long, long, int, Atom, Atom*, int*, unsigned long*, unsigned long*, unsigned char**);
    typedef int (*XFreeFunc)(void*);
    typedef int (*XGetWindowAttributesFunc)(Display*, Window, XWindowAttributes*);
    typedef int (*XRaiseWindowFunc)(Display*, Window);
    typedef int (*XLowerWindowFunc)(Display*, Window);
    typedef int (*XSetInputFocusFunc)(Display*, Window, int, Time);
    typedef int (*XReparentWindowFunc)(Display*, Window, Window, int, int);
    typedef int (*XMapWindowFunc)(Display*, Window);
    typedef int (*XResizeWindowFunc)(Display*, Window, unsigned int, unsigned int);
    typedef int (*XSelectInputFunc)(Display*, Window, long);
    typedef int (*XFlushFunc)(Display*);
    typedef int (*XSyncFunc)(Display*, int);
    typedef int (*XPendingFunc)(Display*);
    typedef int (*XNextEventFunc)(Display*, XEvent*);
    typedef int (*XGrabPointerFunc)(Display*, Window, int, unsigned int, int, int, Window, Cursor, Time);
    typedef int (*XUngrabPointerFunc)(Display*, Time);
    typedef int (*XGrabKeyboardFunc)(Display*, Window, int, int, int, Time);
    typedef int (*XUngrabKeyboardFunc)(Display*, Time);
    typedef Cursor (*XCreateFontCursorFunc)(Display*, unsigned int);
    typedef int (*XFreeCursorFunc)(Display*, Cursor);
    typedef KeySym (*XLookupKeysymFunc)(XKeyEvent*, int);
    typedef int (*XQueryTreeFunc)(Display*, Window, Window*, Window*, Window**, unsigned int*);

    // 形状扩展函数
    typedef void (*XShapeCombineRectanglesFunc)(Display*, Window, int, int, int, XRectangle*, int, int, int);
    typedef void (*XShapeCombineMaskFunc)(Display*, Window, int, int, int, Pixmap, int);

    // 函数指针成员
    XOpenDisplayFunc m_openDisplay = nullptr;
    XCloseDisplayFunc m_closeDisplay = nullptr;
    XDefaultScreenFunc m_defaultScreen = nullptr;
    XRootWindowFunc m_rootWindow = nullptr;
    XDefaultRootWindowFunc m_defaultRootWindow = nullptr;
    XConnectionNumberFunc m_connectionNumber = nullptr;
    XInternAtomFunc m_internAtom = nullptr;
    XGetAtomNameFunc m_getAtomName = nullptr;
    XGetWindowPropertyFunc m_getWindowProperty = nullptr;
    XFreeFunc m_xFree = nullptr;
    XGetWindowAttributesFunc m_getWindowAttributes = nullptr;
    XRaiseWindowFunc m_raiseWindow = nullptr;
    XLowerWindowFunc m_lowerWindow = nullptr;
    XSetInputFocusFunc m_setInputFocus = nullptr;
    XReparentWindowFunc m_reparentWindow = nullptr;
    XMapWindowFunc m_mapWindow = nullptr;
    XResizeWindowFunc m_resizeWindow = nullptr;
    XSelectInputFunc m_selectInput = nullptr;
    XFlushFunc m_flush = nullptr;
    XSyncFunc m_sync = nullptr;
    XPendingFunc m_pending = nullptr;
    XNextEventFunc m_nextEvent = nullptr;
    XGrabPointerFunc m_grabPointer = nullptr;
    XUngrabPointerFunc m_ungrabPointer = nullptr;
    XGrabKeyboardFunc m_grabKeyboard = nullptr;
    XUngrabKeyboardFunc m_ungrabKeyboard = nullptr;
    XCreateFontCursorFunc m_createFontCursor = nullptr;
    XFreeCursorFunc m_freeCursor = nullptr;
    XLookupKeysymFunc m_lookupKeysym = nullptr;
    XQueryTreeFunc m_queryTree = nullptr;

    XShapeCombineRectanglesFunc m_shapeCombineRectangles = nullptr;
    XShapeCombineMaskFunc m_shapeCombineMask = nullptr;

    Display *m_display = nullptr;
};

class WindowSelector : public QObject
{
public:
    WindowSelector(X11_LoaderPrivate *loader, std::function<void(bool, unsigned long)> cb);
    ~WindowSelector();
    bool start();
private:
    void finish(bool success, unsigned long win);
    static Window tryFindClientWindow(X11_LoaderPrivate *loader, Window win, Atom wmStateAtom);
    static Window getClientWindow(X11_LoaderPrivate *loader, Window win);

    X11_LoaderPrivate *m_loader;
    std::function<void(bool, unsigned long)> m_callback;
    QSocketNotifier *m_notifier = nullptr;
    Cursor m_cursor = 0;
};

X11_Loader *X11_Loader::instance()
{
    X11_Loader *tmp = m_instance.load(std::memory_order_acquire);
    if (tmp == nullptr)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.load(std::memory_order_relaxed);
        if (tmp == nullptr)
        {
            tmp = new X11_Loader();
            m_instance.store(tmp, std::memory_order_release);
        }
    }
    return tmp;
}
void X11_Loader::cleanup()
{
    X11_Loader *tmp = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        tmp = m_instance.exchange(nullptr, std::memory_order_acq_rel);
    }
    if (tmp)
    {
        delete tmp;
    }
}
X11_Loader::X11_Loader(QObject *parent)
    : QObject(parent), d(new X11_LoaderPrivate())
{
    loadLibrary();
}
X11_Loader::~X11_Loader()
{
    delete d;
}
bool X11_Loader::isLoaded() const
{
    return d->m_display != nullptr;
}
P_Version X11_Loader::loader_version()
{
    return P_Version{0, 0, 1};
}
int X11_Loader::loadLibrary(bool force)
{
    int retX11 = Global_Loader::instance()->loadLibrary(
        {Global_Loader::defaultPath_X11, "libX11.so.6", "libX11.so"},
        {
            {reinterpret_cast<void**>(&d->m_openDisplay), {"XOpenDisplay"}},
            {reinterpret_cast<void**>(&d->m_closeDisplay), {"XCloseDisplay"}},
            {reinterpret_cast<void**>(&d->m_defaultScreen), {"XDefaultScreen"}},
            {reinterpret_cast<void**>(&d->m_rootWindow), {"XRootWindow"}},
            {reinterpret_cast<void**>(&d->m_defaultRootWindow), {"XDefaultRootWindow"}},
            {reinterpret_cast<void**>(&d->m_connectionNumber), {"XConnectionNumber"}},
            {reinterpret_cast<void**>(&d->m_internAtom), {"XInternAtom"}},
            {reinterpret_cast<void**>(&d->m_getAtomName), {"XGetAtomName"}},
            {reinterpret_cast<void**>(&d->m_getWindowProperty), {"XGetWindowProperty"}},
            {reinterpret_cast<void**>(&d->m_xFree), {"XFree"}},
            {reinterpret_cast<void**>(&d->m_getWindowAttributes), {"XGetWindowAttributes"}},
            {reinterpret_cast<void**>(&d->m_raiseWindow), {"XRaiseWindow"}},
            {reinterpret_cast<void**>(&d->m_lowerWindow), {"XLowerWindow"}},
            {reinterpret_cast<void**>(&d->m_setInputFocus), {"XSetInputFocus"}},
            {reinterpret_cast<void**>(&d->m_reparentWindow), {"XReparentWindow"}},
            {reinterpret_cast<void**>(&d->m_mapWindow), {"XMapWindow"}},
            {reinterpret_cast<void**>(&d->m_resizeWindow), {"XResizeWindow"}},
            {reinterpret_cast<void**>(&d->m_selectInput), {"XSelectInput"}},
            {reinterpret_cast<void**>(&d->m_flush), {"XFlush"}},
            {reinterpret_cast<void**>(&d->m_sync), {"XSync"}},
            {reinterpret_cast<void**>(&d->m_pending), {"XPending"}},
            {reinterpret_cast<void**>(&d->m_nextEvent), {"XNextEvent"}},
            {reinterpret_cast<void**>(&d->m_grabPointer), {"XGrabPointer"}},
            {reinterpret_cast<void**>(&d->m_ungrabPointer), {"XUngrabPointer"}},
            {reinterpret_cast<void**>(&d->m_grabKeyboard), {"XGrabKeyboard"}},
            {reinterpret_cast<void**>(&d->m_ungrabKeyboard), {"XUngrabKeyboard"}},
            {reinterpret_cast<void**>(&d->m_createFontCursor), {"XCreateFontCursor"}},
            {reinterpret_cast<void**>(&d->m_freeCursor), {"XFreeCursor"}},
            {reinterpret_cast<void**>(&d->m_lookupKeysym), {"XLookupKeysym"}},
            {reinterpret_cast<void**>(&d->m_queryTree), {"XQueryTree"}}
        },
        "X11",
        force
    );

    // 加载形状扩展（libXext）
    int retXext = Global_Loader::instance()->loadLibrary(
        {Global_Loader::defaultPath_Xext, "libXext.so.6", "libXext.so"},
        {
            {reinterpret_cast<void**>(&d->m_shapeCombineRectangles), {"XShapeCombineRectangles"}},
            {reinterpret_cast<void**>(&d->m_shapeCombineMask), {"XShapeCombineMask"}}
        },
        "Xext",
        force
    );

    // [patch:harden_loaders]
    if (!d->m_openDisplay || !d->m_closeDisplay
        || !d->m_defaultScreen || !d->m_rootWindow
        || !d->m_connectionNumber
        || !d->m_internAtom || !d->m_getWindowProperty || !d->m_xFree
        || !d->m_raiseWindow || !d->m_lowerWindow
        || !d->m_setInputFocus || !d->m_flush
        || !d->m_getWindowAttributes
        || !d->m_defaultRootWindow)
    {
        return -1;
    }
    d->m_display = d->m_openDisplay(nullptr);
    if (!d->m_display)
    {
        return -1;
    }

    return Global_Loader::mergeLoadResults({retX11, retXext});
}
bool X11_Loader::getWindowPropertyRaw(unsigned long window, const QString &propertyName,
                                      unsigned long reqType, QByteArray &data,
                                      unsigned long *actualType, int *actualFormat) const
{
    if (!isLoaded())
    {
        return false;
    }

    Atom atom = d->m_internAtom(d->m_display, propertyName.toUtf8().constData(), X11_False);
    if (atom == X11_None)
    {
        return false;
    }

    Atom actType;
    int actFmt;
    unsigned long nitems, bytesAfter;
    unsigned char *propData = nullptr;

    int status = d->m_getWindowProperty(d->m_display, window, atom, 0, 10000, X11_False,
                                        reqType, &actType, &actFmt, &nitems, &bytesAfter, &propData);
    if (status != X11_Success)
    {
        return false;
    }

    if (propData && nitems > 0)
    {
        int bytes = static_cast<int>(nitems * static_cast<unsigned long>(actFmt / 8));
        data = QByteArray(reinterpret_cast<const char*>(propData), bytes);
    }
    else
    {
        data.clear();
    }

    if (actualType)
    {
        *actualType = actType;
    }
    if (actualFormat)
    {
        *actualFormat = actFmt;
    }

    if (propData)
    {
        d->m_xFree(propData);
    }
    return true;
}
QString X11_Loader::getAtomName(unsigned long atom) const
{
    if (!isLoaded() || !d->m_getAtomName)
    {
        return QString();
    }

    char *name = d->m_getAtomName(d->m_display, atom);
    if (!name)
    {
        return QString();
    }

    QString result = QString::fromUtf8(name);
    if (d->m_xFree)
    {
        d->m_xFree(name);
    }
    return result;
}
QString X11_Loader::getWindowPropertyString(unsigned long id, const QString &propertyName, unsigned long type) const
{
    QByteArray data;
    unsigned long actualType;
    int actualFormat;
    if (!getWindowPropertyRaw(id, propertyName, type, data, &actualType, &actualFormat))
    {
        return QString();
    }
    if (actualType != type || actualFormat != 8 || data.isEmpty())
    {
        return QString();
    }
    return QString::fromUtf8(data.constData(), data.size());
}
pid_t X11_Loader::getWindowPid(unsigned long window)
{
    if (!isLoaded())
    {
        return -1;
    }

    Atom actualType;
    int actualFormat;
    unsigned long nitems, bytesAfter;
    unsigned char *data = nullptr;
    pid_t pid = -1;

    Atom atom = d->m_internAtom(d->m_display, "_NET_WM_PID", X11_False);
    if (d->m_getWindowProperty(d->m_display, window, atom, 0, 1, X11_False, X11_XA_CARDINAL,
                               &actualType, &actualFormat, &nitems, &bytesAfter, &data) == X11_Success && data)
    {
        if (nitems > 0)
        {
            pid = *reinterpret_cast<pid_t *>(data);
        }
        d->m_xFree(data);
    }
    return pid;
}
bool X11_Loader::isWindowValid(unsigned long id) const
{
    if (!isLoaded())
    {
        return false;
    }
    XWindowAttributes attrs;
    return d->m_getWindowAttributes(d->m_display, id, &attrs) != 0;
}
void X11_Loader::raiseWindow(unsigned long window)
{
    if (isLoaded() && d->m_raiseWindow && d->m_flush)
    {
        d->m_raiseWindow(d->m_display, window);
        d->m_flush(d->m_display);
    }
}
void X11_Loader::lowerWindow(unsigned long window)
{
    if (isLoaded() && d->m_lowerWindow && d->m_flush)
    {
        d->m_lowerWindow(d->m_display, window);
        d->m_flush(d->m_display);
    }
}
void X11_Loader::setInputFocus(unsigned long window)
{
    if (isLoaded() && d->m_setInputFocus && d->m_flush)
    {
        d->m_setInputFocus(d->m_display, window, X11_RevertToParent, X11_CurrentTime);
        d->m_flush(d->m_display);
    }
}
void X11_Loader::flush()
{
    if (isLoaded() && d->m_flush)
    {
        d->m_flush(d->m_display);
    }
}
QWidget* X11_Loader::mergeWindow(unsigned long window, QWidget *container)
{
    if (!isLoaded())
    {
        return nullptr;
    }
    XWindowAttributes attr;
    if (!d->m_getWindowAttributes(d->m_display, window, &attr))
    {
        return nullptr;
    }
    return QWidget::createWindowContainer(QWindow::fromWinId(window), container);
}
void X11_Loader::breakWindow(unsigned long window, QWidget *targetWidget, QWidget *container)
{
    if (!targetWidget || !isLoaded())
    {
        return;
    }
    targetWidget->setParent(nullptr);
    targetWidget->deleteLater();

    Window root = d->m_defaultRootWindow(d->m_display);
    d->m_selectInput(d->m_display, window, 0);
    d->m_reparentWindow(d->m_display, window, root, container->mapToGlobal(QPoint(0,0)).x(), container->mapToGlobal(QPoint(0,0)).y());
    d->m_mapWindow(d->m_display, window);
    d->m_resizeWindow(d->m_display, window, static_cast<unsigned int>(container->width()), static_cast<unsigned int>(container->height()));
    d->m_setInputFocus(d->m_display, window, X11_RevertToParent, X11_CurrentTime);
    d->m_flush(d->m_display);
}
void X11_Loader::setRectangularShape(unsigned long window, int radius, QSize size)
{
    if (!isLoaded() || !d->m_shapeCombineRectangles)
    {
        return;
    }
    int width = size.width(), height = size.height();

    if (radius <= 0 || radius > width / 2 || radius > height / 2)
    {
        XRectangle rect = {0, 0, static_cast<unsigned short>(width), static_cast<unsigned short>(height)};
        d->m_shapeCombineRectangles(d->m_display, window, X11_ShapeBounding, 0, 0, &rect, 1, X11_ShapeSet, X11_Unsorted);
        d->m_flush(d->m_display);
        return;
    }

    XRectangle *rects = new XRectangle[2 * radius + 1];
    int count = 0;

    if (width > 2 * radius && height > 0)
    {
        rects[count++] = {static_cast<short>(radius), 0, static_cast<unsigned short>(width - 2 * radius), static_cast<unsigned short>(height)};
    }

    for (int i = 0; i < radius; ++i)
    {
        double dx = sqrt(radius * radius - i * i);
        int x_start = radius - static_cast<int>(dx);
        int width_side = radius - x_start;
        int y = radius - i;
        int h = height - 2 * radius + 2 * i;

        if (width_side > 0 && h > 0)
        {
            rects[count++] = {static_cast<short>(x_start), static_cast<short>(y), static_cast<unsigned short>(width_side), static_cast<unsigned short>(h)};
            rects[count++] = {static_cast<short>(width - radius), static_cast<short>(y), static_cast<unsigned short>(width_side), static_cast<unsigned short>(h)};
        }
    }

    if (count > 0)
    {
        d->m_shapeCombineRectangles(d->m_display, window, X11_ShapeBounding, 0, 0, rects, count, X11_ShapeSet, X11_Unsorted);
        d->m_flush(d->m_display);
    }
    delete[] rects;
}
void X11_Loader::clearRectangularShape(unsigned long window)
{
    if (!isLoaded() || !d->m_shapeCombineMask)
    {
        return;
    }
    d->m_shapeCombineMask(d->m_display, window, X11_ShapeBounding, 0, 0, X11_None, X11_ShapeSet);
    d->m_shapeCombineMask(d->m_display, window, X11_ShapeInput, 0, 0, X11_None, X11_ShapeSet);
    d->m_flush(d->m_display);
}
void X11_Loader::intersectRegion(unsigned long window, const XRectangle *rects, int count)
{
    if (!isLoaded() || !d->m_shapeCombineRectangles || !rects || count <= 0)
    {
        return;
    }
    XRectangle *copy = new XRectangle[count];
    for (int i = 0; i < count; ++i)
    {
        copy[i] = rects[i];
    }
    d->m_shapeCombineRectangles(d->m_display, window, X11_ShapeBounding, 0, 0,
                                copy, count, X11_ShapeIntersect, X11_Unsorted);
    delete[] copy;
    d->m_flush(d->m_display);
}
void X11_Loader::selectWindowFromUser(std::function<void(bool, unsigned long)> callback)
{
    if (!isLoaded())
    {
        callback(false, 0);
        return;
    }
    WindowSelector *selector = new WindowSelector(d, callback);
    selector->start();
}
void X11_Loader::moveToWorkspace(int &human_index, bool &workspace_donotshow, QWidget *widget, QRect &screen_geometry)
{
    int workspace_count = 0;
    if (!isLoaded())
    {
        return;
    }
    Atom desktop_atom = d->m_internAtom(d->m_display, "_NET_CURRENT_DESKTOP", X11_False);
    Atom type;
    int format;
    unsigned long nitems, bytes;
    unsigned char *data = nullptr;
    if (d->m_getWindowProperty(d->m_display, d->m_defaultRootWindow(d->m_display), desktop_atom, 0, 1, X11_False, X11_XA_CARDINAL,
                               &type, &format, &nitems, &bytes, &data) == X11_Success && data)
    {
        workspace_count = static_cast<int>(*reinterpret_cast<long *>(data));
        d->m_xFree(data);
    }

    unsigned long winId = static_cast<unsigned long>(widget->winId());
    if (human_index == 0 || human_index - 1 == workspace_count)
    {
        workspace_donotshow = false;
        widget->setGeometry(screen_geometry);
        widget->setEnabled(true);
        d->m_raiseWindow(d->m_display, winId);
    }
    else
    {
        workspace_donotshow = true;
        widget->setGeometry(QRect(-101, -101, 100, 100));
        widget->setEnabled(false);
        d->m_lowerWindow(d->m_display, winId);
    }
    d->m_flush(d->m_display);
}
void X11_Loader::setAsDesktop(QWidget *widget)
{
    widget->setAttribute(Qt::WA_X11NetWmWindowTypeDesktop, true);
}
QPixmap X11_Loader::grabWindow(unsigned long window, int x, int y, int w, int h)
{
    QScreen *screen = QGuiApplication::primaryScreen();
    if (!screen)
    {
        return QPixmap();
    }
    return screen->grabWindow(window, x, y, w, h);
}
unsigned long X11_Loader::rootWindow(int screen) const
{
    if (!isLoaded())
    {
        return 0;
    }
    if (screen < 0)
    {
        screen = d->m_defaultScreen(d->m_display);
    }
    return d->m_rootWindow(d->m_display, screen);
}
int X11_Loader::defaultScreen() const
{
    if (!isLoaded())
    {
        return -1;
    }
    return d->m_defaultScreen(d->m_display);
}
int X11_Loader::connectionNumber() const
{
    if (!isLoaded())
    {
        return -1;
    }
    return d->m_connectionNumber(d->m_display);
}

X11_LoaderPrivate::~X11_LoaderPrivate()
{
    if (m_display && m_closeDisplay)
    {
        m_closeDisplay(m_display);
        m_display = nullptr;
    }
}

WindowSelector::WindowSelector(X11_LoaderPrivate *loader, std::function<void (bool, unsigned long)> cb)
    : QObject(nullptr), m_loader(loader), m_callback(cb)
{}
WindowSelector::~WindowSelector()
{
    if (m_notifier)
    {
        m_notifier->setEnabled(false);
        m_notifier->deleteLater();
        m_notifier = nullptr;
    }
    if (m_loader->m_display)
    {
        m_loader->m_ungrabPointer(m_loader->m_display, X11_CurrentTime);
        m_loader->m_ungrabKeyboard(m_loader->m_display, X11_CurrentTime);
        if (m_cursor)
        {
            m_loader->m_freeCursor(m_loader->m_display, m_cursor);
            m_cursor = 0;
        }
    }
}
bool WindowSelector::start()
{
    X11_LoaderPrivate *l = m_loader;
    if (!l->m_display)
    {
        finish(false, 0);
        return false;
    }
    int screen = l->m_defaultScreen(l->m_display);
    Window root = l->m_rootWindow(l->m_display, screen);

    m_cursor = l->m_createFontCursor(l->m_display, X11_XC_crosshair);
    if (!m_cursor)
    {
        finish(false, 0);
        return false;
    }
    int grab = l->m_grabPointer(l->m_display, root, X11_False, X11_ButtonPressMask | X11_ButtonReleaseMask | X11_PointerMotionMask,
                                X11_GrabModeAsync, X11_GrabModeAsync, X11_None, m_cursor, X11_CurrentTime);
    if (grab != X11_GrabSuccess)
    {
        finish(false, 0);
        return false;
    }
    l->m_grabKeyboard(l->m_display, root, X11_False, X11_GrabModeAsync, X11_GrabModeAsync, X11_CurrentTime);
    l->m_sync(l->m_display, X11_False);

    int xfd = l->m_connectionNumber(l->m_display);
    m_notifier = new QSocketNotifier(xfd, QSocketNotifier::Read, this);
    connect(m_notifier, &QSocketNotifier::activated, this, [this]()
    {
        X11_LoaderPrivate *l = m_loader;
        while (l->m_display && l->m_pending(l->m_display) > 0)
        {
            XEvent ev;
            l->m_nextEvent(l->m_display, &ev);
            if (ev.type == X11_ButtonPress)
            {
                Window target = ev.xbutton.subwindow;
                if (target == X11_None)
                {
                    target = l->m_rootWindow(l->m_display, l->m_defaultScreen(l->m_display));
                }
                Window client = getClientWindow(m_loader, target);
                finish(true, client);
                return;
            }
            else if (ev.type == X11_KeyPress)
            {
                KeySym keysym = l->m_lookupKeysym(&ev.xkey, 0);
                if (keysym == X11_XK_Escape)
                {
                    finish(false, 0);
                    return;
                }
            }
        }
    });
    return true;
}
void WindowSelector::finish(bool success, unsigned long win)
{
    if (m_notifier)
    {
        m_notifier->setEnabled(false);
        m_notifier->deleteLater();
        m_notifier = nullptr;
    }
    X11_LoaderPrivate *l = m_loader;
    if (l->m_display)
    {
        l->m_ungrabPointer(l->m_display, X11_CurrentTime);
        if (m_cursor)
        {
            l->m_freeCursor(l->m_display, m_cursor);
            m_cursor = 0;
        }
    }
    if (m_callback)
    {
        m_callback(success, win);
    }
    this->deleteLater();
}
Window WindowSelector::tryFindClientWindow(X11_LoaderPrivate *loader, Window win, Atom wmStateAtom)
{
    Display *d = loader->m_display;
    Window root, parent;
    Window *children;
    unsigned int nchildren;
    if (!loader->m_queryTree(d, win, &root, &parent, &children, &nchildren))
    {
        return 0;
    }
    Window result = 0;
    for (unsigned int i = 0; !result && i < nchildren; i++)
    {
        Atom actualType;
        int actualFormat;
        unsigned long nitems, bytesAfter;
        unsigned char *data = nullptr;
        loader->m_getWindowProperty(d, children[i], wmStateAtom, 0, 0, X11_False, X11_AnyPropertyType,
                                    &actualType, &actualFormat, &nitems, &bytesAfter, &data);
        if (data)
        {
            loader->m_xFree(data);
        }
        if (actualType != X11_None)
        {
            result = children[i];
        }
    }
    for (unsigned int i = 0; !result && i < nchildren; i++)
    {
        result = tryFindClientWindow(loader, children[i], wmStateAtom);
    }
    if (children)
    {
        loader->m_xFree(children);
    }
    return result;
}
Window WindowSelector::getClientWindow(X11_LoaderPrivate *loader, Window win)
{
    Display *d = loader->m_display;
    Atom wmStateAtom = loader->m_internAtom(d, "WM_STATE", X11_True);
    if (wmStateAtom == X11_None)
    {
        return win;
    }
    Atom actualType;
    int actualFormat;
    unsigned long nitems, bytesAfter;
    unsigned char *data = nullptr;
    loader->m_getWindowProperty(d, win, wmStateAtom, 0, 0, X11_False, X11_AnyPropertyType,
                                &actualType, &actualFormat, &nitems, &bytesAfter, &data);
    if (data)
    {
        loader->m_xFree(data);
    }
    if (actualType != X11_None)
    {
        return win;
    }
    Window result = tryFindClientWindow(loader, win, wmStateAtom);
    return result ? result : win;
}
