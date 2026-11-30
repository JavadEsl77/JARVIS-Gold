#include "linux_window_integration.hpp"

#include <QGuiApplication>
#include <QWindow>

#if defined(Q_OS_WIN)
#include <windows.h>
#endif

#if defined(Q_OS_LINUX) && defined(JARVIS_HAVE_X11)
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#endif

namespace LinuxWindowIntegration {

#if defined(Q_OS_WIN)
namespace {

bool isDesktopClass(const wchar_t* name)
{
    return name && (wcscmp(name, L"Progman") == 0 || wcscmp(name, L"WorkerW") == 0);
}

HWND lowestDesktopWindow(HWND self)
{
    HWND lowest = nullptr;
    for (HWND current = GetTopWindow(nullptr); current != nullptr;
         current = GetWindow(current, GW_HWNDNEXT)) {
        if (current == self || !IsWindowVisible(current))
            continue;
        wchar_t className[64]{};
        GetClassNameW(current, className, 64);
        if (isDesktopClass(className))
            lowest = current;
    }
    return lowest;
}

void ensureWorkerW()
{
    if (HWND progman = FindWindowW(L"Progman", nullptr))
        SendNotifyMessageW(progman, 0x052C, 0, 0);
}

void sendBehindApplications(HWND hwnd)
{
    HWND desktop = lowestDesktopWindow(hwnd);
    SetWindowPos(hwnd, desktop ? desktop : HWND_BOTTOM, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

} // namespace
#endif

void apply(QWindow* window)
{
    if (!window)
        return;

    window->setFlag(Qt::FramelessWindowHint, true);
    window->setFlag(Qt::Tool, true);
    window->setFlag(Qt::WindowStaysOnBottomHint, true);

#if defined(Q_OS_WIN)
    ensureWorkerW();
    sendBehindApplications(reinterpret_cast<HWND>(window->winId()));
#endif

#if defined(Q_OS_LINUX) && defined(JARVIS_HAVE_X11)
    if (!QGuiApplication::platformName().contains(QStringLiteral("xcb"), Qt::CaseInsensitive))
        return;

    Display* display = XOpenDisplay(nullptr);
    if (!display)
        return;

    const Window nativeWindow = static_cast<Window>(window->winId());
    const Atom netWindowType = XInternAtom(display, "_NET_WM_WINDOW_TYPE", False);
    const Atom desktopType = XInternAtom(display, "_NET_WM_WINDOW_TYPE_DESKTOP", False);
    XChangeProperty(display, nativeWindow, netWindowType, XA_ATOM, 32, PropModeReplace,
                    reinterpret_cast<const unsigned char*>(&desktopType), 1);

    const Atom netState = XInternAtom(display, "_NET_WM_STATE", False);
    const Atom states[] = {
        XInternAtom(display, "_NET_WM_STATE_BELOW", False),
        XInternAtom(display, "_NET_WM_STATE_STICKY", False),
        XInternAtom(display, "_NET_WM_STATE_SKIP_TASKBAR", False),
        XInternAtom(display, "_NET_WM_STATE_SKIP_PAGER", False)
    };
    XChangeProperty(display, nativeWindow, netState, XA_ATOM, 32, PropModeReplace,
                    reinterpret_cast<const unsigned char*>(states), 4);

    const Atom netDesktop = XInternAtom(display, "_NET_WM_DESKTOP", False);
    const unsigned long allDesktops = 0xFFFFFFFFUL;
    XChangeProperty(display, nativeWindow, netDesktop, XA_CARDINAL, 32, PropModeReplace,
                    reinterpret_cast<const unsigned char*>(&allDesktops), 1);
    XFlush(display);
    XCloseDisplay(display);
#endif
}

void maintain(QWindow* window)
{
    if (!window)
        return;
#if defined(Q_OS_WIN)
    ensureWorkerW();
    sendBehindApplications(reinterpret_cast<HWND>(window->winId()));
#elif defined(Q_OS_LINUX) && defined(JARVIS_HAVE_X11)
    if (QGuiApplication::platformName().contains(QStringLiteral("xcb"), Qt::CaseInsensitive))
        apply(window);
#else
    Q_UNUSED(window);
#endif
}

} // namespace LinuxWindowIntegration

