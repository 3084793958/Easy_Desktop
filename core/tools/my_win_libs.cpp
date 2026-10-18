#include "my_win_libs.h"
#ifdef USE_PLATFORM_WIN32
#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#ifndef _WIN32_WINNT
#  define _WIN32_WINNT 0x0600
#endif
#include <QWidget>
#include <windows.h>

void My_Win_Libs::raise(void *hwnd)
{
    if (!hwnd)
    {
        return;
    }
    HWND target = static_cast<HWND>(hwnd);
    if (!IsWindow(target))
    {
        return;
    }
    if (IsIconic(target))
    {
        ShowWindow(target, SW_RESTORE);
    }
    SetWindowPos(target, HWND_TOPMOST, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    SetWindowPos(target, HWND_NOTOPMOST, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    SetForegroundWindow(target);
}
void My_Win_Libs::setAsDesktop(QWidget *w)
{
    if (!w)
    {
        return;
    }
    HWND hwnd = static_cast<HWND>(reinterpret_cast<void *>(w->winId()));
    if (!hwnd)
    {
        w->setWindowFlag(Qt::WindowStaysOnBottomHint, true);
        return;
    }
    HWND progman = FindWindowW(L"Progman", nullptr);
    if (!progman)
    {
        w->setWindowFlag(Qt::WindowStaysOnBottomHint, true);
        return;
    }
    DWORD_PTR result = 0;
    SendMessageTimeoutW(progman, 0x052C, 0, 0, SMTO_NORMAL, 1000, &result);
    HWND workerw = nullptr;
    EnumWindows([](HWND top, LPARAM lparam) -> BOOL
    {
        HWND *out = reinterpret_cast<HWND *>(lparam);
        HWND shell = FindWindowExW(top, nullptr, L"SHELLDLL_DefView", nullptr);
        if (shell)
        {
            *out = FindWindowExW(nullptr, top, L"WorkerW", nullptr);
            return FALSE;
        }
        return TRUE;
    }, reinterpret_cast<LPARAM>(&workerw));
    if (!workerw)
    {
        w->setWindowFlag(Qt::WindowStaysOnBottomHint, true);
        return;
    }
    SetParent(hwnd, workerw);
    LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    style &= ~(WS_POPUP | WS_CAPTION | WS_THICKFRAME);
    style |= WS_CHILD;
    SetWindowLongPtrW(hwnd, GWL_STYLE, style);
    LONG_PTR exstyle = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    exstyle &= ~WS_EX_APPWINDOW;
    SetWindowLongPtrW(hwnd, GWL_EXSTYLE, exstyle);
    RECT rc;
    GetClientRect(workerw, &rc);
    SetWindowPos(hwnd, nullptr, 0, 0,
                 rc.right - rc.left, rc.bottom - rc.top,
                 SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    ShowWindow(hwnd, SW_SHOW);
}
#endif // USE_PLATFORM_WIN32
