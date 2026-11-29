#include "widget_app.hpp"

#include <commctrl.h>
#include <windowsx.h>
#include <shellapi.h>
#include <uxtheme.h>
#include <dwmapi.h>
#pragma comment(lib,"uxtheme.lib")
#pragma comment(lib,"dwmapi.lib")

#include <filesystem>

#include "../models/market_data_io.hpp"
#include "../models/persian_format.hpp"
#include "../platform/desktop_zorder.hpp"
#include "../platform/logging.hpp"
#include "../platform/startup.hpp"
#include "../resource_ids.hpp"
#include "../ui/dashboard_renderer.hpp"

namespace jarvis {
namespace {

constexpr const wchar_t* kWindowClass = L"JarvisGoldWidgetClass";
constexpr const wchar_t* kWindowTitle = L"J.A.R.V.I.S Gold";

// Tray context-menu command ids.
constexpr UINT IDM_REFRESH = 1001;
constexpr UINT IDM_STARTUP = 1002;
constexpr UINT IDM_EXIT = 1003;
constexpr UINT IDM_SETTINGS = 1004;

constexpr COLORREF kSettingsBg = RGB(12,15,21);
constexpr COLORREF kSettingsPanel = RGB(32,37,47);
constexpr COLORREF kSettingsText = RGB(235,237,241);
constexpr COLORREF kSettingsMuted = RGB(145,152,166);

HFONT SettingsFont() {
    static HFONT font = nullptr;
    static HANDLE fontResource = nullptr;
    if (font != nullptr) return font;

    HMODULE module = GetModuleHandleW(nullptr);
    HRSRC resource = FindResourceW(module, MAKEINTRESOURCEW(IDR_VAZIRMATN), RT_RCDATA);
    HGLOBAL loaded = resource ? LoadResource(module, resource) : nullptr;
    void* bytes = loaded ? LockResource(loaded) : nullptr;
    DWORD size = resource ? SizeofResource(module, resource) : 0;
    DWORD added = 0;
    if (bytes != nullptr && size > 0)
        fontResource = AddFontMemResourceEx(bytes, size, nullptr, &added);

    font = CreateFontW(-16, 0, 0, 0, FW_MEDIUM, FALSE, FALSE, FALSE,
                       ARABIC_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                       CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Vazirmatn UI");
    return font;
}

COLORREF SettingsAccent(HWND dialog) {
    switch (SendDlgItemMessageW(dialog,201,CB_GETCURSEL,0,0)) {
        case 1: return RGB(64,184,133);
        case 2: return RGB(82,148,230);
        default: return RGB(245,174,26);
    }
}

INT_PTR CALLBACK SettingsProc(HWND dialog, UINT message, WPARAM command, LPARAM param) {
    static constexpr bool AppConfig::* fields[] = {
        &AppConfig::showGold18,
        &AppConfig::showMesghal,
        &AppConfig::showOunce,
        &AppConfig::showDollar,
        &AppConfig::showCoins,
        &AppConfig::showCoinNim,
        &AppConfig::showCoinRob,
        &AppConfig::showCoinGhadim,
        &AppConfig::showCoinParsian,
        &AppConfig::showCoinArzesh,
        &AppConfig::showCoinHobab,
    };
    static constexpr const wchar_t* themes[] = {L"gold", L"emerald", L"blue"};

    if (message == WM_CTLCOLORDLG || message == WM_CTLCOLORSTATIC ||
        message == WM_CTLCOLORBTN || message == WM_CTLCOLORLISTBOX) {
        auto dc = reinterpret_cast<HDC>(command);
        auto bg = message == WM_CTLCOLORLISTBOX ? kSettingsPanel : kSettingsBg;
        int controlId = GetDlgCtrlID(reinterpret_cast<HWND>(param));
        SetTextColor(dc, controlId == 203 ? SettingsAccent(dialog) : kSettingsText);
        SetBkColor(dc,bg);
        SetDCBrushColor(dc,bg);
        return reinterpret_cast<INT_PTR>(GetStockObject(DC_BRUSH));
    }

    if (message == WM_MEASUREITEM) {
        auto& measure = *reinterpret_cast<MEASUREITEMSTRUCT*>(param);
        if (measure.CtlType == ODT_COMBOBOX) {
            measure.itemHeight = 26;
            return TRUE;
        }
    }

    if (message == WM_DRAWITEM) {
        auto& item = *reinterpret_cast<DRAWITEMSTRUCT*>(param);
        auto dc = item.hDC;
        int saved = SaveDC(dc);
        SelectObject(dc, SettingsFont());
        SelectObject(dc, GetStockObject(DC_BRUSH));
        SelectObject(dc, GetStockObject(NULL_PEN));
        SetBkMode(dc, TRANSPARENT);

        if (item.CtlType == ODT_COMBOBOX) {
            const bool selected = (item.itemState & ODS_SELECTED) != 0;
            const bool field = (item.itemState & ODS_COMBOBOXEDIT) != 0;
            SetDCBrushColor(dc, selected ? SettingsAccent(dialog) : kSettingsPanel);
            if (field) {
                RoundRect(dc, item.rcItem.left, item.rcItem.top,
                          item.rcItem.right, item.rcItem.bottom, 8, 8);
                HPEN border = CreatePen(PS_SOLID, 1, selected ? SettingsAccent(dialog)
                                                             : RGB(55,62,75));
                auto oldPen = SelectObject(dc, border);
                SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
                RoundRect(dc, item.rcItem.left, item.rcItem.top,
                          item.rcItem.right, item.rcItem.bottom, 8, 8);
                SelectObject(dc, oldPen);
                DeleteObject(border);
                SelectObject(dc, GetStockObject(DC_BRUSH));
            } else {
                FillRect(dc, &item.rcItem, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
            }

            wchar_t label[64]{};
            int index = item.itemID == UINT(-1)
                            ? static_cast<int>(SendMessageW(item.hwndItem, CB_GETCURSEL, 0, 0))
                            : static_cast<int>(item.itemID);
            if (index >= 0)
                SendMessageW(item.hwndItem, CB_GETLBTEXT, index,
                             reinterpret_cast<LPARAM>(label));
            RECT text = item.rcItem;
            text.left += 10;
            text.right -= 8;
            SetTextColor(dc, selected ? kSettingsBg : kSettingsText);
            DrawTextW(dc, label, -1, &text,
                      DT_RIGHT | DT_SINGLELINE | DT_VCENTER | DT_RTLREADING |
                      DT_END_ELLIPSIS);
            if (item.itemState & ODS_FOCUS) {
                RECT focus = item.rcItem;
                InflateRect(&focus, -3, -3);
                DrawFocusRect(dc, &focus);
            }
            RestoreDC(dc, saved);
            return TRUE;
        }

        if (item.CtlID >= 210 && item.CtlID <= 220) {
            SetDCBrushColor(dc, kSettingsBg);
            FillRect(dc, &item.rcItem, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
            if (item.itemState & (ODS_SELECTED | ODS_HOTLIGHT | ODS_FOCUS)) {
                SetDCBrushColor(dc, RGB(24,29,38));
                RoundRect(dc, item.rcItem.left, item.rcItem.top,
                          item.rcItem.right, item.rcItem.bottom, 8, 8);
            }

            const bool checked = GetWindowLongPtrW(item.hwndItem, GWLP_USERDATA) != 0;
            RECT box{item.rcItem.right - 18, item.rcItem.top + 2,
                     item.rcItem.right - 4, item.rcItem.top + 16};
            SetDCBrushColor(dc, checked ? SettingsAccent(dialog) : kSettingsPanel);
            RoundRect(dc, box.left, box.top, box.right, box.bottom, 5, 5);
            HPEN border = CreatePen(PS_SOLID, 1, checked ? SettingsAccent(dialog)
                                                        : RGB(88,96,110));
            auto oldPen = SelectObject(dc, border);
            SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
            RoundRect(dc, box.left, box.top, box.right, box.bottom, 5, 5);
            SelectObject(dc, oldPen);
            DeleteObject(border);

            if (checked) {
                HPEN tick = CreatePen(PS_SOLID, 2, kSettingsBg);
                oldPen = SelectObject(dc, tick);
                MoveToEx(dc, box.left + 3, box.top + 7, nullptr);
                LineTo(dc, box.left + 6, box.top + 10);
                LineTo(dc, box.right - 3, box.top + 4);
                SelectObject(dc, oldPen);
                DeleteObject(tick);
            }

            wchar_t label[48]{};
            GetWindowTextW(item.hwndItem, label, 48);
            RECT text = item.rcItem;
            text.right = box.left - 7;
            SetTextColor(dc, checked ? kSettingsText : kSettingsMuted);
            DrawTextW(dc, label, -1, &text,
                      DT_RIGHT | DT_SINGLELINE | DT_VCENTER | DT_RTLREADING |
                      DT_END_ELLIPSIS);
            RestoreDC(dc, saved);
            return TRUE;
        }

        if (item.CtlID == 205) {
            SetDCBrushColor(dc, (item.itemState & ODS_SELECTED) ? RGB(115,42,42)
                                                               : kSettingsPanel);
            RoundRect(dc, item.rcItem.left, item.rcItem.top,
                      item.rcItem.right, item.rcItem.bottom, 8, 8);
            SetTextColor(dc, kSettingsText);
            auto rect = item.rcItem;
            DrawTextW(dc, L"×", 1, &rect,
                      DT_CENTER | DT_SINGLELINE | DT_VCENTER);
            RestoreDC(dc, saved);
            return TRUE;
        }

        if (item.CtlID == IDOK || item.CtlID == IDCANCEL) {
            const bool save = item.CtlID == IDOK;
            SetDCBrushColor(dc, kSettingsBg);
            FillRect(dc, &item.rcItem, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
            SetDCBrushColor(dc, save ? SettingsAccent(dialog) : kSettingsPanel);
            auto rect = item.rcItem;
            if (item.itemState & ODS_SELECTED) InflateRect(&rect, -1, -1);
            RoundRect(dc, rect.left, rect.top, rect.right, rect.bottom, 9, 9);
            SetTextColor(dc, save ? kSettingsBg : kSettingsText);
            wchar_t label[32]{};
            GetWindowTextW(item.hwndItem, label, 32);
            DrawTextW(dc, label, -1, &rect,
                      DT_CENTER | DT_SINGLELINE | DT_VCENTER | DT_RTLREADING);
            RestoreDC(dc, saved);
            return TRUE;
        }

        RestoreDC(dc, saved);
        return FALSE;
    }

    if (message == WM_COMMAND && LOWORD(command) == 201 && HIWORD(command) == CBN_SELCHANGE) {
        RedrawWindow(dialog,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN);
        return TRUE;
    }
    if (message == WM_COMMAND && LOWORD(command) >= 210 && LOWORD(command) <= 220 &&
        HIWORD(command) == BN_CLICKED) {
        HWND control = GetDlgItem(dialog, LOWORD(command));
        SetWindowLongPtrW(control, GWLP_USERDATA,
                          GetWindowLongPtrW(control, GWLP_USERDATA) == 0 ? 1 : 0);
        InvalidateRect(control, nullptr, TRUE);
        return TRUE;
    }

    if (message == WM_NCHITTEST) {
        POINT point{GET_X_LPARAM(param), GET_Y_LPARAM(param)};
        ScreenToClient(dialog, &point);
        if (point.y < 34) return HTCAPTION;
    }

    if (message == WM_PAINT) {
        PAINTSTRUCT paint{};
        HDC dc = BeginPaint(dialog, &paint);
        RECT client{};
        GetClientRect(dialog, &client);
        HPEN line = CreatePen(PS_SOLID, 1, RGB(38,44,55));
        auto oldPen = SelectObject(dc, line);
        MoveToEx(dc, 10, 34, nullptr);
        LineTo(dc, client.right - 10, 34);
        SelectObject(dc, oldPen);
        DeleteObject(line);
        EndPaint(dialog, &paint);
        return TRUE;
    }

    if (message == WM_INITDIALOG) {
        BOOL dark = TRUE;
        DwmSetWindowAttribute(dialog,20,&dark,sizeof(dark));
        DWORD roundedCorners = 2;
        DwmSetWindowAttribute(dialog,33,&roundedCorners,sizeof(roundedCorners));
        RECT client{};
        GetClientRect(dialog, &client);
        SetWindowRgn(dialog, CreateRoundRectRgn(0, 0, client.right + 1,
                                               client.bottom + 1, 18, 18), TRUE);
        HFONT font = SettingsFont();
        SendMessageW(dialog, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
        for (HWND child = GetWindow(dialog, GW_CHILD); child != nullptr;
             child = GetWindow(child, GW_HWNDNEXT))
            SendMessageW(child, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
        for (int id : {201,202}) SetWindowTheme(GetDlgItem(dialog,id),L"DarkMode_CFD",nullptr);
        for (int id = 210; id <= 220; ++id)
            SetWindowTheme(GetDlgItem(dialog,id),L"",L"");
        auto& cfg = *reinterpret_cast<AppConfig*>(param);
        SetWindowLongPtrW(dialog, DWLP_USER, param);
        for (auto name : {L"طلایی", L"زمردی", L"آبی"})
            SendDlgItemMessageW(dialog,201,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(name));
        SendDlgItemMessageW(dialog,201,CB_SETCURSEL,cfg.theme == L"blue" ? 2 : cfg.theme == L"emerald",0);
        auto addInterval = [&](int seconds) {
            auto label = seconds % 60 == 0 ? ToPersianDigits(std::to_wstring(seconds/60)) + L" دقیقه"
                                           : ToPersianDigits(std::to_wstring(seconds)) + L" ثانیه";
            auto idx = SendDlgItemMessageW(dialog,202,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(label.c_str()));
            SendDlgItemMessageW(dialog,202,CB_SETITEMDATA,idx,seconds);
            if (seconds == cfg.refreshSeconds) SendDlgItemMessageW(dialog,202,CB_SETCURSEL,idx,0);
        };
        addInterval(30);
        for (int m = 1; m <= 60; ++m) addInterval(60*m);
        if (cfg.refreshSeconds != 30 && cfg.refreshSeconds % 60) addInterval(cfg.refreshSeconds);
        for (int i = 0; i < std::size(fields); ++i)
            SetWindowLongPtrW(GetDlgItem(dialog, 210 + i), GWLP_USERDATA,
                              cfg.*fields[i] ? 1 : 0);
        return TRUE;
    }
    if (message == WM_COMMAND && LOWORD(command) == IDOK) {
        auto& cfg = *reinterpret_cast<AppConfig*>(GetWindowLongPtrW(dialog,DWLP_USER));
        auto theme = SendDlgItemMessageW(dialog,201,CB_GETCURSEL,0,0);
        if (theme >= 0 && theme < 3) cfg.theme = themes[theme];
        auto idx = SendDlgItemMessageW(dialog,202,CB_GETCURSEL,0,0);
        if (idx >= 0) cfg.refreshSeconds = int(SendDlgItemMessageW(dialog,202,CB_GETITEMDATA,idx,0));
        for (int i = 0; i < std::size(fields); ++i)
            cfg.*fields[i] = GetWindowLongPtrW(GetDlgItem(dialog, 210 + i),
                                               GWLP_USERDATA) != 0;
        EndDialog(dialog,IDOK);
        return TRUE;
    }
    if (message == WM_CLOSE ||
        (message == WM_COMMAND && (LOWORD(command) == IDCANCEL || LOWORD(command) == 205))) {
        EndDialog(dialog,IDCANCEL);
        return TRUE;
    }
    return FALSE;
}

bool IsHeaderControl(float x, float y) {
    return y >= 18 && y <= 50 && ((x >= 20 && x <= 82) || (x >= 90 && x <= 164));
}

std::string WideToUtf8(const std::wstring& w) {
    if (w.empty()) {
        return {};
    }
    int len = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0,
                                  nullptr, nullptr);
    std::string out(static_cast<size_t>(len), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), out.data(), len,
                        nullptr, nullptr);
    return out;
}

std::wstring Utf8ToWide(const std::string& s) {
    if (s.empty()) {
        return {};
    }
    int len = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring out(static_cast<size_t>(len), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), out.data(), len);
    return out;
}

bool WriteTextFile(const std::wstring& path, const std::string& utf8) {
    HANDLE f = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) {
        return false;
    }
    DWORD written = 0;
    BOOL ok = WriteFile(f, utf8.data(), static_cast<DWORD>(utf8.size()), &written, nullptr);
    CloseHandle(f);
    return ok != FALSE && written == utf8.size();
}

std::string ReadTextFile(const std::wstring& path) {
    HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) {
        return {};
    }
    LARGE_INTEGER size{};
    GetFileSizeEx(f, &size);
    std::string out(static_cast<size_t>(size.QuadPart), '\0');
    DWORD read = 0;
    BOOL ok = ReadFile(f, out.data(), static_cast<DWORD>(out.size()), &read, nullptr);
    CloseHandle(f);
    if (ok == FALSE) {
        return {};
    }
    out.resize(read);
    return out;
}

int RefreshDelaySeconds(int baseSeconds, int consecutiveFailures) {
    // Exponential backoff on failures: base, 2x, 4x, 8x ... capped at 1h.
    int shift = consecutiveFailures < 0 ? 0 : (consecutiveFailures > 4 ? 4 : consecutiveFailures);
    long long delay = static_cast<long long>(baseSeconds) << shift;
    if (delay > 3600) {
        delay = 3600;
    }
    return static_cast<int>(delay);
}

}  // namespace

WidgetApp::WidgetApp(HINSTANCE instance)
    : instance_(instance), renderer_(graphics_, surface_) {}

WidgetApp::~WidgetApp() {
    Shutdown();
}

int WidgetApp::Run() {
    Logger::Initialize();
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    settingsPath_ = SettingsPath();
    cachePath_ = CachePath();
    config_.Load(settingsPath_);
    apiBaseUtf8_ = WideToUtf8(config_.values.apiBase);

    DesktopZOrder::EnsureWorkerWExists();
    taskbarCreatedMsg_ = DesktopZOrder::RegisterTaskbarCreatedMessage();

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = &WidgetApp::WndProc;
    wc.hInstance = instance_;
    wc.hIcon = LoadIconW(instance_, MAKEINTRESOURCEW(IDI_APPICON));
    wc.hIconSm = wc.hIcon;
    wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));  // IDC_ARROW
    wc.lpszClassName = kWindowClass;
    if (RegisterClassExW(&wc) == 0) {
        Logger::Error(L"RegisterClassExW failed: %lu", GetLastError());
        return 1;
    }

    if (!CreateMainWindow()) {
        return 1;
    }

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

LRESULT CALLBACK WidgetApp::WndProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    WidgetApp* self = reinterpret_cast<WidgetApp*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (message == WM_NCCREATE) {
        auto* create = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<WidgetApp*>(create->lpCreateParams);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    }
    if (self != nullptr) {
        return self->HandleMessage(window, message, wParam, lParam);
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

bool WidgetApp::CreateMainWindow() {
    RestoreGeometry();

    const float dipW = DashboardRenderer::ContentWidthDip();
    const float dipH = DashboardRenderer::ContentHeightDip(config_.values);
    const UINT dpi = GetDpiForSystem();
    dpiScale_ = static_cast<float>(dpi) / 96.0f;
    const int w = static_cast<int>(dipW * dpiScale_ + 0.5f);
    const int h = static_cast<int>(dipH * dpiScale_ + 0.5f);

    int x = config_.values.x;
    int y = config_.values.y;
    if (!config_.values.hasPosition || config_.values.width <= 0) {
        // Center on the primary monitor work area.
        RECT work{};
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
        x = work.left + (work.right - work.left - w) / 2;
        y = work.top + (work.bottom - work.top - h) / 2;
    }

    hwnd_ = CreateWindowExW(
        // Keep the widget out of Alt+Tab, but allow normal mouse hit-testing
        // so the header can be dragged reliably.
        WS_EX_TOOLWINDOW | WS_EX_NOREDIRECTIONBITMAP,
        kWindowClass, kWindowTitle, WS_POPUP | WS_VISIBLE, x, y, w, h,
        nullptr, nullptr, instance_, this);
    if (hwnd_ == nullptr) {
        Logger::Error(L"CreateWindowExW failed: %lu", GetLastError());
        return false;
    }

    // Per-monitor DPI for this window.
    dpiScale_ = static_cast<float>(GetDpiForWindow(hwnd_)) / 96.0f;

    // The window was sized with the *system* DPI before it existed; on
    // monitors with a different DPI the client area is wrong. Resize it to
    // the exact content size for this monitor, keeping its center.
    {
        const int wantW = static_cast<int>(dipW * dpiScale_ + 0.5f);
        const int wantH = static_cast<int>(dipH * dpiScale_ + 0.5f);
        RECT wr{};
        GetWindowRect(hwnd_, &wr);
        if ((wr.right - wr.left) != wantW || (wr.bottom - wr.top) != wantH) {
            const int cx = (wr.left + wr.right) / 2;
            const int cy = (wr.top + wr.bottom) / 2;
            SetWindowPos(hwnd_, nullptr, cx - wantW / 2, cy - wantH / 2, wantW, wantH,
                         SWP_NOZORDER | SWP_NOACTIVATE);
        }
    }

    if (!InitGraphics()) {
        Logger::Error(L"Graphics initialization failed");
        // Continue anyway: window stays usable for dragging/tray, just blank.
    }
    InitTray();
    InitData();

    // Place behind all normal windows, then keep it there.
    DesktopZOrder::SendBehindAllWindows(hwnd_);
    DesktopZOrder::ClampToVisibleMonitor(hwnd_);

    SetTimer(hwnd_, TIMER_CLOCK, 1000, nullptr);
    SetTimer(hwnd_, TIMER_ZORDER, 5000, nullptr);

    ShowWindow(hwnd_, SW_SHOW);
    UpdateWindow(hwnd_);
    return true;
}

bool WidgetApp::InitGraphics() {
    if (!graphics_.Initialize(instance_)) {
        return false;
    }
    if (!surface_.Initialize(graphics_)) {
        return false;
    }
    if (!surface_.BindWindow(hwnd_)) {
        return false;
    }
    if (!renderer_.Initialize()) {
        return false;
    }
    RECT rc{};
    GetClientRect(hwnd_, &rc);
    renderer_.SetSurfaceSize(rc.right - rc.left, rc.bottom - rc.top);
    graphicsReady_ = true;
    Render();
    return true;
}

void WidgetApp::InitTray() {
    icon_ = static_cast<HICON>(LoadImageW(instance_, MAKEINTRESOURCEW(IDI_APPICON), IMAGE_ICON,
                                         GetSystemMetrics(SM_CXSMICON),
                                         GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR));
    tray_.Create(instance_, hwnd_, WM_APP + 2, icon_ ? icon_ : nullptr);
}

void WidgetApp::InitData() {
    // Show last-known-good data immediately if a cache exists.
    haveSnapshot_ = LoadSnapshotCache();
    if (haveSnapshot_) {
        snapshotFromCache_ = true;
        connection_ = ConnectionState::Stale;
        statusText_ = L"داده ذخیره‌شده — در حال اتصال…";
    }
    // Fetch immediately; schedule the next regular poll so the 1s clock
    // tick cannot trigger a duplicate fetch if this one finishes quickly.
    // OnFetchDone reschedules precisely on completion.
    nextRefreshTick_ = GetTickCount64() +
                       static_cast<ULONGLONG>(config_.values.refreshSeconds) * 1000ULL;
    RequestFetch();
}

void WidgetApp::RequestFetch() {
    if (fetching_.exchange(true)) {
        return;  // a fetch is already running
    }
    // The previous worker always finishes before fetching_ clears, but join
    // defensively so worker_ is never reassigned while joinable.
    if (worker_.joinable()) {
        worker_.join();
    }
    HWND notify = hwnd_;
    worker_ = std::thread([this, notify]() { WorkerFetch(notify); });
}

void WidgetApp::WorkerFetch(HWND notify) {
    MarketSnapshot base;
    {
        std::lock_guard lock(snapshotMutex_);
        base = snapshot_;
    }
    GoldBotApi api(apiBaseUtf8_);
    ApiResult result = api.FetchAll(base.hasAnyData ? &base : nullptr);

    {
        std::lock_guard lock(resultMutex_);
        pendingResult_ = std::move(result);
        resultPending_ = true;
    }
    if (notify != nullptr && !quitRequested_) {
        PostMessageW(notify, WM_APP_FETCH_DONE, 0, 0);
    }
    fetching_ = false;
}

void WidgetApp::OnFetchDone(const ApiResult& result) {
    bool gotData = false;
    {
        std::lock_guard lock(snapshotMutex_);
        if (result.ok) {
            snapshot_ = result.snapshot;
            haveSnapshot_ = true;
            snapshotFromCache_ = false;
            connection_ = ConnectionState::Online;
            consecutiveFailures_ = 0;
            statusText_ = L"متصل";
            gotData = true;
        } else {
            consecutiveFailures_++;
            connection_ = snapshot_.hasAnyData ? ConnectionState::Stale
                                                : ConnectionState::Error;
            statusText_ = L"خطا: " + Utf8ToWide(result.error);
            if (statusText_.size() > 60) {
                statusText_.resize(60);
            }
        }
    }

    const int delay = RefreshDelaySeconds(config_.values.refreshSeconds, consecutiveFailures_);
    nextRefreshTick_ = GetTickCount64() + static_cast<ULONGLONG>(delay) * 1000ULL;

    if (gotData) {
        SaveSnapshotCache();
    }
    Render();
}

bool WidgetApp::LoadSnapshotCache() {
    if (cachePath_.empty()) {
        return false;
    }
    std::string text = ReadTextFile(cachePath_);
    if (text.empty()) {
        return false;
    }
    MarketSnapshot snap;
    if (!SnapshotFromJson(text, snap)) {
        Logger::Warn(L"Snapshot cache parse failed");
        return false;
    }
    std::lock_guard lock(snapshotMutex_);
    snapshot_ = std::move(snap);
    return snapshot_.hasAnyData;
}

void WidgetApp::SaveSnapshotCache() {
    if (cachePath_.empty()) {
        return;
    }
    MarketSnapshot snap;
    {
        std::lock_guard lock(snapshotMutex_);
        snap = snapshot_;
    }
    WriteTextFile(cachePath_, SnapshotToJson(snap));
}

void WidgetApp::BuildUiFrame(UiFrame& frame) {
    {
        std::lock_guard lock(snapshotMutex_);
        frame.snapshot = snapshot_;
    }
    frame.connection = connection_;
    frame.statusText = statusText_;
    frame.fromCache = snapshotFromCache_;
    frame.theme = config_.values.theme;
    frame.showGold18 = config_.values.showGold18;
    frame.showMesghal = config_.values.showMesghal;
    frame.showOunce = config_.values.showOunce;
    frame.showCoins = config_.values.showCoins;
    frame.showDollar = config_.values.showDollar;
    frame.showCoinNim = config_.values.showCoinNim;
    frame.showCoinRob = config_.values.showCoinRob;
    frame.showCoinGhadim = config_.values.showCoinGhadim;
    frame.showCoinParsian = config_.values.showCoinParsian;
    frame.showCoinArzesh = config_.values.showCoinArzesh;
    frame.showCoinHobab = config_.values.showCoinHobab;

    // "آخرین بروزرسانی: ۱۴:۳۲" from the newest API history timestamp.
    std::string stamp = frame.snapshot.latestDataTime;
    if (stamp.empty()) {
        stamp = frame.snapshot.fetchedAtUtc;
    }
    if (!stamp.empty()) {
        std::wstring local = Utf8ToWide(FormatApiTimeLocal(stamp));
        frame.lastUpdateText = L"آخرین بروزرسانی: " + ToPersianDigits(local);
    } else {
        frame.lastUpdateText = L"هنوز داده‌ای دریافت نشده";
    }

    if (nextRefreshTick_ != 0) {
        ULONGLONG now = GetTickCount64();
        if (nextRefreshTick_ > now) {
            frame.nextRefreshSeconds =
                static_cast<int>((nextRefreshTick_ - now) / 1000ULL);
        } else {
            frame.nextRefreshSeconds = 0;
        }
    } else {
        frame.nextRefreshSeconds = -1;
    }
}

void WidgetApp::Render() {
    if (!graphicsReady_ || hwnd_ == nullptr) {
        return;
    }
    UiFrame frame;
    BuildUiFrame(frame);
    if (!renderer_.Render(frame, dpiScale_)) {
        // Device lost (monitor/DPI change, driver reset): rebuild the whole
        // graphics chain and retry once. The 1s clock tick keeps retrying
        // automatically if recovery itself fails.
        if (RecoverGraphics()) {
            renderer_.Render(frame, dpiScale_);
        }
    }
}

bool WidgetApp::RecoverGraphics() {
    Logger::Warn(L"Graphics device lost; rebuilding render pipeline");
    surface_.UnbindWindow();
    surface_.Shutdown();
    graphics_.Shutdown();
    graphicsReady_ = false;

    if (!graphics_.Initialize(instance_) || !surface_.Initialize(graphics_) ||
        !surface_.BindWindow(hwnd_) || !renderer_.Initialize()) {
        Logger::Error(L"Graphics recovery failed");
        return false;
    }
    RECT rc{};
    GetClientRect(hwnd_, &rc);
    renderer_.SetSurfaceSize(rc.right - rc.left, rc.bottom - rc.top);
    graphicsReady_ = true;
    return true;
}

void WidgetApp::UpdateCountdown() {
    // The 1-second clock tick keeps the countdown text fresh; rendering is
    // cheap for this card size.
    if (GetTickCount64() >= nextRefreshTick_ && nextRefreshTick_ != 0 && !fetching_) {
        nextRefreshTick_ = GetTickCount64() + 1000;  // avoid spin while fetch runs
        RequestFetch();
    }
}

void WidgetApp::SaveGeometry() {
    if (hwnd_ == nullptr) {
        return;
    }
    RECT rc{};
    GetWindowRect(hwnd_, &rc);
    config_.values.x = rc.left;
    config_.values.y = rc.top;
    config_.values.width = rc.right - rc.left;
    config_.values.height = rc.bottom - rc.top;
    config_.values.hasPosition = true;
    config_.Save(settingsPath_);
}

void WidgetApp::RestoreGeometry() {
    config_.values.hasPosition = config_.values.hasPosition && config_.values.width > 0 && config_.values.height > 0;
}

void WidgetApp::SetStartupEnabled(bool enable) {
    wchar_t exePath[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    if (Startup::SetEnabled(enable, exePath)) {
        config_.values.startWithWindows = enable;
        config_.Save(settingsPath_);
    } else {
        Logger::Warn(L"Failed to update startup registry key");
    }
}

void WidgetApp::ShowSettings() {
    Config draft = config_;
    const auto result = DialogBoxParamW(instance_, MAKEINTRESOURCEW(110), hwnd_,
                                        SettingsProc, reinterpret_cast<LPARAM>(&draft.values));
    if (result != IDOK) return;
    if (!draft.Save(settingsPath_)) {
        MessageBoxW(hwnd_, L"ذخیرهٔ تنظیمات انجام نشد.", L"تنظیمات", MB_ICONERROR);
        return;
    }
    if (draft.values.refreshSeconds != config_.values.refreshSeconds)
        nextRefreshTick_ = GetTickCount64() + 1000ULL * draft.values.refreshSeconds;
    config_ = std::move(draft);
    SetWindowPos(hwnd_, nullptr, 0, 0, int(DashboardRenderer::ContentWidthDip()*dpiScale_+0.5f),
                 int(DashboardRenderer::ContentHeightDip(config_.values)*dpiScale_+0.5f),
                 SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    Render();
}

void WidgetApp::ShowTrayMenu() {
    HMENU menu = CreatePopupMenu();
    if (menu == nullptr) {
        return;
    }
    AppendMenuW(menu, MF_STRING, IDM_REFRESH, L"بروزرسانی الآن");
    AppendMenuW(menu, MF_STRING, IDM_SETTINGS, L"تنظیمات");
    AppendMenuW(menu, MF_STRING | (config_.values.startWithWindows ? MF_CHECKED : 0), IDM_STARTUP,
                L"اجرای خودکار با ویندوز");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, IDM_EXIT, L"خروج");

    POINT pt{};
    GetCursorPos(&pt);
    SetForegroundWindow(hwnd_);  // required for the menu to dismiss properly
    UINT cmd = TrackPopupMenuEx(menu, TPM_RETURNCMD | TPM_NONOTIFY, pt.x, pt.y, hwnd_, nullptr);
    DestroyMenu(menu);

    switch (cmd) {
        case IDM_SETTINGS: ShowSettings(); break;
        case IDM_REFRESH:
            nextRefreshTick_ = 0;
            RequestFetch();
            break;
        case IDM_STARTUP:
            SetStartupEnabled(!config_.values.startWithWindows);
            break;
        case IDM_EXIT:
            DestroyWindow(hwnd_);
            break;
        default:
            break;
    }
}

void WidgetApp::Shutdown() {
    if (shuttingDown_) {
        return;
    }
    shuttingDown_ = true;
    quitRequested_ = true;
    SaveGeometry();
    if (hwnd_ != nullptr) {
        KillTimer(hwnd_, TIMER_CLOCK);
        KillTimer(hwnd_, TIMER_ZORDER);
    }
    tray_.Destroy();
    surface_.UnbindWindow();
    graphics_.Shutdown();
    if (icon_ != nullptr) {
        DestroyIcon(icon_);
        icon_ = nullptr;
    }
    Logger::Shutdown();
    if (worker_.joinable()) {
        worker_.detach();  // fetch is bounded by WinHTTP timeouts; let it finish
    }
}

LRESULT WidgetApp::HandleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_CREATE:
            return 0;

        case WM_SIZE:
            if (graphicsReady_) {
                RECT rc{};
                GetClientRect(window, &rc);
                renderer_.SetSurfaceSize(rc.right - rc.left, rc.bottom - rc.top);
                Render();
            }
            return 0;

        case WM_DPICHANGED: {
            const RECT* suggested = reinterpret_cast<const RECT*>(lParam);
            dpiScale_ = static_cast<float>(GetDpiForWindow(window)) / 96.0f;
            // The widget is fixed-size: keep the content-sized rectangle for
            // the new DPI instead of Windows' aspect-preserving suggestion.
            const int wantW = static_cast<int>(DashboardRenderer::ContentWidthDip() * dpiScale_ + 0.5f);
            const int wantH = static_cast<int>(DashboardRenderer::ContentHeightDip(config_.values) * dpiScale_ + 0.5f);
            SetWindowPos(window, nullptr, suggested->left, suggested->top, wantW, wantH,
                         SWP_NOZORDER | SWP_NOACTIVATE);
            if (graphicsReady_) {
                RECT rc{};
                GetClientRect(window, &rc);
                renderer_.SetSurfaceSize(rc.right - rc.left, rc.bottom - rc.top);
                Render();
            }
            return 0;
        }

        case WM_ERASEBKGND:
            return 1;  // DComp surface provides all pixels

        case WM_MOUSEACTIVATE:
            // Receive mouse input without taking keyboard focus from the
            // user's active application.
            return MA_NOACTIVATE;

        case WM_LBUTTONUP: {
            POINT pt{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            const float dipX = static_cast<float>(pt.x) / dpiScale_;
            const float dipY = static_cast<float>(pt.y) / dpiScale_;
            if (IsHeaderControl(dipX, dipY)) {
                if (dipX <= 82) {
                    // Refresh control.
                    nextRefreshTick_ = 0;
                    RequestFetch();
                } else {
                    ShowSettings();
                }
                return 0;
            }
            return 0;
        }

        case WM_PAINT: {
            PAINTSTRUCT ps;
            BeginPaint(window, &ps);
            Render();
            EndPaint(window, &ps);
            return 0;
        }

        case WM_NCHITTEST: {
            // Drag anywhere on the header band; the rest is client area.
            POINT pt{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            ScreenToClient(window, &pt);
            const float dipY = static_cast<float>(pt.y) / dpiScale_;
            const float dipX = static_cast<float>(pt.x) / dpiScale_;
            if (IsHeaderControl(dipX, dipY)) {
                return HTCLIENT;
            }
            if (dipY < 58.0f) {
                return HTCAPTION;
            }
            return HTCLIENT;
        }

        case WM_EXITSIZEMOVE:
            SaveGeometry();
            return 0;

        case WM_TIMER:
            if (wParam == TIMER_CLOCK) {
                UpdateCountdown();
                Render();
            } else if (wParam == TIMER_ZORDER) {
                DesktopZOrder::SendBehindAllWindows(window);
                DesktopZOrder::ClampToVisibleMonitor(window);
            }
            return 0;

        case WM_APP_FETCH_DONE: {
            ApiResult result;
            {
                std::lock_guard lock(resultMutex_);
                if (!resultPending_) {
                    return 0;
                }
                result = std::move(pendingResult_);
                resultPending_ = false;
            }
            OnFetchDone(result);
            return 0;
        }

        case WM_APP + 2:  // tray callback
            if (lParam == WM_RBUTTONUP || lParam == WM_CONTEXTMENU) {
                ShowTrayMenu();
            } else if (lParam == WM_LBUTTONUP || lParam == NIN_SELECT) {
                nextRefreshTick_ = 0;
                RequestFetch();
            }
            return 0;

        case WM_DISPLAYCHANGE:
            DesktopZOrder::ClampToVisibleMonitor(window);
            DesktopZOrder::SendBehindAllWindows(window);
            Render();
            return 0;

        case WM_ENDSESSION:
            if (wParam) {
                Shutdown();
            }
            return 0;

        case WM_CLOSE:
            DestroyWindow(window);
            return 0;

        case WM_DESTROY:
            Shutdown();
            PostQuitMessage(0);
            return 0;

        default:
            break;
    }

    if (taskbarCreatedMsg_ != 0 && message == taskbarCreatedMsg_) {
        // Explorer restarted: re-create desktop ordering assumptions.
        DesktopZOrder::EnsureWorkerWExists();
        DesktopZOrder::SendBehindAllWindows(window);
        DesktopZOrder::ClampToVisibleMonitor(window);
        return 0;
    }

    return DefWindowProcW(window, message, wParam, lParam);
}

}  // namespace jarvis
