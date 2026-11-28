#include "tray_icon.hpp"

#include <shellapi.h>

namespace jarvis {

TrayIcon::~TrayIcon() {
    Destroy();
}

bool TrayIcon::Create(HINSTANCE instance, HWND owner, UINT callbackMessage, HICON icon) {
    nid_ = NOTIFYICONDATAW{};
    nid_.cbSize = sizeof(nid_);
    nid_.hWnd = owner;
    nid_.uID = 1;
    nid_.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    nid_.uCallbackMessage = callbackMessage;
    nid_.hIcon = icon ? icon : LoadIconW(instance, MAKEINTRESOURCEW(32512));
    wcsncpy_s(nid_.szTip, L"J.A.R.V.I.S Gold", _TRUNCATE);
    added_ = Shell_NotifyIconW(NIM_ADD, &nid_) != FALSE;
    return added_;
}

void TrayIcon::Destroy() {
    if (added_) {
        Shell_NotifyIconW(NIM_DELETE, &nid_);
        added_ = false;
    }
}

void TrayIcon::SetTooltip(const wchar_t* text) {
    if (!added_) {
        return;
    }
    wcsncpy_s(nid_.szTip, text ? text : L"", _TRUNCATE);
    Shell_NotifyIconW(NIM_MODIFY, &nid_);
}

void TrayIcon::SetVisible(bool visible) {
    if (!added_) {
        return;
    }
    if (visible) {
        Shell_NotifyIconW(NIM_MODIFY, &nid_);
    } else {
        Shell_NotifyIconW(NIM_DELETE, &nid_);
        added_ = false;
    }
}

}  // namespace jarvis
