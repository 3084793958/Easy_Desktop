#ifndef X11_INTERNAL_TYPES_H
#define X11_INTERNAL_TYPES_H

typedef unsigned long XID;
typedef XID Window;
typedef XID Atom;
typedef unsigned long Time;
typedef unsigned long Colormap;
typedef unsigned long Cursor;
typedef unsigned long Drawable;
typedef unsigned long KeySym;
typedef unsigned long Mask;
typedef unsigned long VisualID;
typedef unsigned long Pixmap;

typedef struct _XDisplay Display;

#define X11_None                 0L
#define X11_False                0
#define X11_True                 1
#define X11_Success              0
#define X11_BadRequest           1
#define X11_BadValue             2
#define X11_BadWindow            3
#define X11_BadPixmap            4
#define X11_BadAtom              5
#define X11_BadCursor            6
#define X11_BadFont              7
#define X11_BadMatch             8
#define X11_BadDrawable          9
#define X11_BadAccess            10
#define X11_BadAlloc             11
#define X11_BadColor             12
#define X11_BadGC                13
#define X11_BadIDChoice          14
#define X11_BadName              15
#define X11_BadLength            16
#define X11_BadImplementation    17

#define X11_CurrentTime          0L
#define X11_RevertToParent       2
#define X11_GrabModeAsync        1
#define X11_GrabModeSync         0
#define X11_GrabSuccess          0


#define X11_ButtonPressMask      (1L<<2)
#define X11_ButtonReleaseMask    (1L<<3)
#define X11_PointerMotionMask    (1L<<6)
#define X11_KeyPressMask         (1L<<0)
#define X11_KeyReleaseMask       (1L<<1)
#define X11_StructureNotifyMask  (1L<<17)
#define X11_SubstructureNotifyMask (1L<<19)
#define X11_ExposureMask         (1L<<15)
#define X11_PropertyChangeMask   (1L<<22)
#define X11_EnterWindowMask      (1L<<4)
#define X11_LeaveWindowMask      (1L<<5)
#define X11_FocusChangeMask      (1L<<21)


#define X11_KeyPress             2
#define X11_KeyRelease           3
#define X11_ButtonPress          4
#define X11_ButtonRelease        5
#define X11_MotionNotify         6
#define X11_EnterNotify          7
#define X11_LeaveNotify          8
#define X11_FocusIn              9
#define X11_FocusOut             10
#define X11_KeymapNotify         11
#define X11_Expose               12
#define X11_GraphicsExpose       13
#define X11_NoExpose             14
#define X11_VisibilityNotify     15
#define X11_CreateNotify         16
#define X11_DestroyNotify        17
#define X11_UnmapNotify          18
#define X11_MapNotify            19
#define X11_MapRequest           20
#define X11_ReparentNotify       21
#define X11_ConfigureNotify      22
#define X11_ConfigureRequest     23
#define X11_GravityNotify        24
#define X11_ResizeRequest        25
#define X11_CirculateNotify      26
#define X11_CirculateRequest     27
#define X11_PropertyNotify       28
#define X11_SelectionClear       29
#define X11_SelectionRequest     30
#define X11_SelectionNotify      31
#define X11_ColormapNotify       32
#define X11_ClientMessage        33
#define X11_MappingNotify        34
#define X11_GenericEvent         35
#define X11_LASTEvent            36


#define X11_XA_STRING            31UL
#define X11_XA_ATOM              4UL
#define X11_XA_CARDINAL          6UL
#define X11_XA_WINDOW            33UL
#define X11_XA_WM_STATE          1UL
#define X11_AnyPropertyType      0UL


#define X11_ShapeBounding        0
#define X11_ShapeClip            1
#define X11_ShapeInput           2
#define X11_ShapeSet             0
#define X11_ShapeUnion           1
#define X11_ShapeIntersect       2
#define X11_ShapeSubtract        3
#define X11_ShapeInvert          4
#define X11_Unsorted             0
#define X11_YSorted              1
#define X11_YXSorted             2
#define X11_YXBanded             3


#define X11_XK_Escape 0xff1b
#define X11_XK_Left   0xff51
#define X11_XK_Right  0xff53
#define X11_XK_Up     0xff52
#define X11_XK_Down   0xff54


#define X11_XC_crosshair 34


typedef struct _XRectangle
{
    short x, y;
    unsigned short width, height;
} XRectangle;

typedef struct
{
    int x, y;
    int width, height;
    int border_width;
    int depth;
    void *visual;
    Window root;
    int class_;
    int bit_gravity;
    int win_gravity;
    int backing_store;
    unsigned long backing_planes;
    unsigned long backing_pixel;
    int save_under;
    Colormap colormap;
    int map_installed;
    int map_state;
    long all_event_masks;
    long your_event_mask;
    long do_not_propagate_mask;
    int override_redirect;
    void *screen;
} XWindowAttributes;

typedef struct
{
    int type;
    unsigned long serial;
    int send_event;
    Display *display;
    Window window;
    Window root;
    Window subwindow;
    Time time;
    int x, y;
    int x_root, y_root;
    unsigned int state;
    unsigned int button;
    int same_screen;
} XButtonEvent;

typedef struct
{
    int type;
    unsigned long serial;
    int send_event;
    Display *display;
    Window window;
    Window root;
    Window subwindow;
    Time time;
    int x, y;
    int x_root, y_root;
    unsigned int state;
    unsigned int keycode;
    int same_screen;
} XKeyEvent;

typedef struct
{
    int type;
    unsigned long serial;
    int send_event;
    Display *display;
    Window window;
    Window root;
    Window subwindow;
    Time time;
    int x, y;
    int x_root, y_root;
    unsigned int state;
    char is_hint;
    int same_screen;
} XMotionEvent;

typedef struct
{
    int type;
    unsigned long serial;
    int send_event;
    Display *display;
    Window window;
} XAnyEvent;

typedef union _XEvent
{
    int type;
    XAnyEvent xany;
    XButtonEvent xbutton;
    XKeyEvent xkey;
    XMotionEvent xmotion;
    long pad[24];
} XEvent;

#endif // X11_INTERNAL_TYPES_H
