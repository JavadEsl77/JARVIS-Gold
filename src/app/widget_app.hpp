#pragma once

#include <windows.h>

#include <atomic>
#include <mutex>
#include <string>
#include <thread>

#include "../api/gold_bot_api.hpp"
#include "../models/market_data.hpp"
#include "../platform/tray_icon.hpp"
#include "../ui/composition_surface.hpp"
#include "../ui/dashboard_renderer.hpp"
#include "../ui/graphics_device.hpp"
#include "config.hpp"

namespace jarvis {

// Top-level controller: owns the widget window, the render pipeline, the
// tray icon, settings persistence and the background fetch scheduling.
class WidgetApp {
public:
    explicit WidgetApp(HINSTANCE instance);
    ~WidgetApp();

    WidgetApp(const WidgetApp&) = delete;
    WidgetApp& operator=(const WidgetApp&) = delete;

    int Run();

private:
    static LRESULT CALLBACK WndProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

    bool CreateMainWindow();
    bool InitGraphics();
    void InitTray();
    void InitData();  // cache load + first fetch

    void RequestFetch();
    void WorkerFetch(HWND notifyWindow);
    void OnFetchDone(const ApiResult& result);
    void SaveSnapshotCache();
    bool LoadSnapshotCache();

    void Render();
    bool RecoverGraphics();  // rebuild D3D/D2D/DComp after device loss
    void BuildUiFrame(UiFrame& frame);
    void UpdateCountdown();

    void SaveGeometry();
    void RestoreGeometry();
    void SetStartupEnabled(bool enable);
    void ShowTrayMenu();
    void ShowSettings();
    void Shutdown();

    static constexpr UINT WM_APP_FETCH_DONE = WM_APP + 1;
    static constexpr UINT_PTR TIMER_CLOCK = 1;
    static constexpr UINT_PTR TIMER_ZORDER = 2;

    HINSTANCE instance_ = nullptr;
    HWND hwnd_ = nullptr;
    HICON icon_ = nullptr;
    UINT taskbarCreatedMsg_ = 0;
    float dpiScale_ = 1.0f;

    Config config_;
    std::wstring settingsPath_;
    std::wstring cachePath_;
    std::string apiBaseUtf8_;

    GraphicsDevice graphics_;
    CompositionSurface surface_;
    DashboardRenderer renderer_;
    TrayIcon tray_;

    // UI-thread-owned market state (snapshotMutex_ guards snapshot_).
    MarketSnapshot snapshot_;
    std::mutex snapshotMutex_;
    bool haveSnapshot_ = false;
    bool snapshotFromCache_ = false;
    ConnectionState connection_ = ConnectionState::Connecting;
    std::wstring statusText_ = L"در حال اتصال…";
    int consecutiveFailures_ = 0;
    ULONGLONG nextRefreshTick_ = 0;  // GetTickCount64-based

    // Worker-thread handoff.
    std::thread worker_;
    std::atomic<bool> fetching_{false};
    std::atomic<bool> quitRequested_{false};
    std::mutex resultMutex_;
    ApiResult pendingResult_;
    bool resultPending_ = false;

    bool graphicsReady_ = false;
    bool shuttingDown_ = false;
};

}  // namespace jarvis
