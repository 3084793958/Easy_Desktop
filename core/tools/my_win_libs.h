#ifndef MY_WIN_LIBS_H
#define MY_WIN_LIBS_H
#ifdef USE_PLATFORM_WIN32
#include <QWidget>
struct My_Win_Libs
{
    static void setAsDesktop(QWidget *w);
    static void raise(void *hwnd);
};
#endif // USE_PLATFORM_WIN32
#endif // MY_WIN_LIBS_H
