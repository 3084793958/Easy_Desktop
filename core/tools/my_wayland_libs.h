#ifndef MY_WAYLAND_LIBS_H
#define MY_WAYLAND_LIBS_H
#ifdef USE_PLATFORM_WAYLAND
#include <QWidget>
struct My_Wayland_Libs
{
    static void setAsDesktop(QWidget *w);
    static void raise();
};
#endif // USE_PLATFORM_WAYLAND
#endif // MY_WAYLAND_LIBS_H
