#pragma once

#include <windows.h>
#include <shellapi.h>

namespace jarvis {

// Notification-area (system tray) icon with a simple callback contract:
// the owner window receives `callbackMessage` with
// lParam = NIN_SELECT / NIN_KEYSELECT / WM_CONTEXTMENU / WM_RBUTTONUP.
class TrayIcon {
public:
    TrayIcon() = default;
    ~TrayIcon();

    TrayIcon(const TrayIcon&) = delete;
    TrayIcon& operator=(const TrayIcon&) = delete;

    bool Create(HINSTANCE instance, HWND owner, UINT callbackMessage, HICON icon);
    void Destroy();
    void SetTooltip(const wchar_t* text);
    // Shows/hides the icon (used if the widget window is ever hidden).
    void SetVisible(bool visible);

private:
    NOTIFYICONDATAW nid_{};
    bool added_ = false;
};

}  // namespace jarvis
