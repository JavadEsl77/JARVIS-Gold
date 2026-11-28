#include "widget_app.hpp"

#include <commctrl.h>
#include <windowsx.h>
#include <shellapi.h>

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
    const float dipH = DashboardRenderer::ContentHeightDip();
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
        WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_NOREDIRECTIONBITMAP,
        kWindowClass, kWindowTitle, WS_POPUP | WS_VISIBLE, x, y, w, h,
        nullptr, nullptr, instance_, this);
    if (hwnd_ == nullptr) {
        Logger::Error(L"CreateWindowExW failed: %lu", GetLastError());
        return false;
    }

    // Per-monitor DPI for this window.
    dpiScale_ = static_cast<float>(GetDpiForWindow(hwnd_)) / 96.0f;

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
    renderer_.Render(frame, dpiScale_);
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

void WidgetApp::ShowTrayMenu() {
    HMENU menu = CreatePopupMenu();
    if (menu == nullptr) {
        return;
    }
    AppendMenuW(menu, MF_STRING, IDM_REFRESH, L"بروزرسانی الآن");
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
            SetWindowPos(window, nullptr, suggested->left, suggested->top,
                         suggested->right - suggested->left,
                         suggested->bottom - suggested->top,
                         SWP_NOZORDER | SWP_NOACTIVATE);
            dpiScale_ = static_cast<float>(GetDpiForWindow(window)) / 96.0f;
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
