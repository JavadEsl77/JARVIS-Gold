#include "desktop_zorder.hpp"

#include "logging.hpp"

#include <algorithm>
#include <iterator>

namespace jarvis {
namespace {

bool IsDesktopWindowClass(const wchar_t* cls) {
    return cls && (wcscmp(cls, L"Progman") == 0 || wcscmp(cls, L"WorkerW") == 0);
}

// Walks the top-level Z-order (top -> bottom) and returns the lowest
// desktop-class window, i.e. the one our widget should sit directly above.
HWND FindLowestDesktopWindow(HWND self) {
    HWND lowest = nullptr;
    for (HWND cur = GetTopWindow(nullptr); cur != nullptr;
         cur = GetWindow(cur, GW_HWNDNEXT)) {
        if (cur == self || !IsWindowVisible(cur)) {
            continue;
        }
        wchar_t cls[64]{};
        GetClassNameW(cur, cls, static_cast<int>(std::size(cls)));
        if (IsDesktopWindowClass(cls)) {
            lowest = cur;  // keep overwriting; last one is the lowest
        }
    }
    return lowest;
}

}  // namespace

namespace DesktopZOrder {

UINT RegisterTaskbarCreatedMessage() {
    return RegisterWindowMessageW(L"TaskbarCreated");
}

void SendBehindAllWindows(HWND window) {
    HWND below = FindLowestDesktopWindow(window);
    if (below == nullptr) {
        // No desktop window found (very unusual); HWND_BOTTOM fallback.
        SetWindowPos(window, HWND_BOTTOM, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        return;
    }
    // Insert directly above `below` so we are beneath every normal window
    // yet remain visible on the desktop.
    SetWindowPos(window, below, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

void EnsureWorkerWExists() {
    HWND progman = FindWindowW(L"Progman", nullptr);
    if (progman == nullptr) {
        return;
    }
    // Undocumented but stable shell message: asks Explorer to create the
    // WorkerW window that hosts the modern wallpaper layer. Sending it when
    // the layer already exists is a no-op.
    SendNotifyMessageW(progman, 0x052C, 0, 0);
}

void ClampToVisibleMonitor(HWND window) {
    RECT rc{};
    GetWindowRect(window, &rc);
    POINT center{(rc.left + rc.right) / 2, (rc.top + rc.bottom) / 2};
    HMONITOR mon = MonitorFromPoint(center, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi{sizeof(mi)};
    if (!GetMonitorInfoW(mon, &mi)) {
        return;
    }
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    // If less than ~32px of the window is inside the monitor, move it to the
    // monitor's work-area origin (or center if it fits).
    RECT inter{};
    if (!IntersectRect(&inter, &rc, &mi.rcWork)) {
        SetWindowPos(window, nullptr, mi.rcWork.left + 24, mi.rcWork.top + 24, 0, 0,
                     SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        return;
    }
    int visibleW = inter.right - inter.left;
    int visibleH = inter.bottom - inter.top;
    if (visibleW < 32 || visibleH < 32) {
        int x = mi.rcWork.left + (mi.rcWork.right - mi.rcWork.left - w) / 2;
        int y = mi.rcWork.top + (mi.rcWork.bottom - mi.rcWork.top - h) / 2;
        x = std::max<int>(mi.rcWork.left, std::min<int>(x, mi.rcWork.right - w));
        y = std::max<int>(mi.rcWork.top, std::min<int>(y, mi.rcWork.bottom - h));
        SetWindowPos(window, nullptr, x, y, 0, 0,
                     SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    }
}

}  // namespace DesktopZOrder
}  // namespace jarvis
