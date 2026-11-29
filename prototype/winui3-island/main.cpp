#include "pch.h"
#include "App.xaml.h"
#include "MainPage.h"

#include <chrono>
#include <algorithm>
#include <iomanip>
#include <sstream>

using Microsoft::WRL::ComPtr;
using namespace winrt;
using namespace Microsoft::UI;

namespace
{
constexpr wchar_t kWindowClass[] = L"JarvisGoldWinUI3IslandPrototype";
constexpr UINT_PTR kZOrderTimer = 1;
constexpr UINT_PTR kDiagnosticTimer = 2;

struct CompositionLayer
{
    ComPtr<ID3D11Device> d3dDevice;
    ComPtr<ID3D11DeviceContext> d3dContext;
    ComPtr<IDXGISwapChain1> swapChain;
    ComPtr<IDCompositionDevice> compositionDevice;
    ComPtr<IDCompositionTarget> compositionTarget;
    ComPtr<IDCompositionVisual> rootVisual;

    bool Initialize(HWND window)
    {
        UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
#if defined(_DEBUG)
        flags |= D3D11_CREATE_DEVICE_DEBUG;
#endif
        D3D_FEATURE_LEVEL levels[]{D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0};
        D3D_FEATURE_LEVEL selected{};
        HRESULT hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags,
                                       levels, ARRAYSIZE(levels), D3D11_SDK_VERSION,
                                       d3dDevice.ReleaseAndGetAddressOf(), &selected,
                                       d3dContext.ReleaseAndGetAddressOf());
        if (FAILED(hr))
        {
            flags &= ~D3D11_CREATE_DEVICE_DEBUG;
            hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, flags,
                                   levels, ARRAYSIZE(levels), D3D11_SDK_VERSION,
                                   d3dDevice.ReleaseAndGetAddressOf(), &selected,
                                   d3dContext.ReleaseAndGetAddressOf());
        }
        if (FAILED(hr)) return false;

        ComPtr<IDXGIDevice> dxgiDevice;
        ComPtr<IDXGIAdapter> adapter;
        ComPtr<IDXGIFactory2> factory;
        if (FAILED(d3dDevice.As(&dxgiDevice)) ||
            FAILED(dxgiDevice->GetAdapter(adapter.ReleaseAndGetAddressOf())) ||
            FAILED(adapter->GetParent(IID_PPV_ARGS(factory.ReleaseAndGetAddressOf()))))
        {
            return false;
        }

        DXGI_SWAP_CHAIN_DESC1 description{};
        description.Width = 1;
        description.Height = 1;
        description.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        description.SampleDesc.Count = 1;
        description.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        description.BufferCount = 2;
        description.Scaling = DXGI_SCALING_STRETCH;
        description.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
        description.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;
        if (FAILED(factory->CreateSwapChainForComposition(
                d3dDevice.Get(), &description, nullptr, swapChain.ReleaseAndGetAddressOf())) ||
            FAILED(DCompositionCreateDevice(dxgiDevice.Get(),
                                            IID_PPV_ARGS(compositionDevice.ReleaseAndGetAddressOf()))) ||
            FAILED(compositionDevice->CreateTargetForHwnd(
                window, TRUE, compositionTarget.ReleaseAndGetAddressOf())) ||
            FAILED(compositionDevice->CreateVisual(rootVisual.ReleaseAndGetAddressOf())) ||
            FAILED(rootVisual->SetContent(swapChain.Get())) ||
            FAILED(compositionTarget->SetRoot(rootVisual.Get())))
        {
            return false;
        }
        return Resize(1, 1);
    }

    bool Resize(UINT width, UINT height)
    {
        if (!swapChain || width == 0 || height == 0) return false;
        if (FAILED(swapChain->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0))) return false;

        ComPtr<ID3D11Texture2D> buffer;
        ComPtr<ID3D11RenderTargetView> renderTarget;
        if (FAILED(swapChain->GetBuffer(0, IID_PPV_ARGS(buffer.ReleaseAndGetAddressOf()))) ||
            FAILED(d3dDevice->CreateRenderTargetView(buffer.Get(), nullptr,
                                                     renderTarget.ReleaseAndGetAddressOf())))
        {
            return false;
        }
        constexpr float transparent[4]{0.0F, 0.0F, 0.0F, 0.0F};
        d3dContext->ClearRenderTargetView(renderTarget.Get(), transparent);
        return SUCCEEDED(swapChain->Present(1, 0)) && SUCCEEDED(compositionDevice->Commit());
    }
};

struct PrototypeState
{
    HWND host{};
    HWND island{};
    UINT taskbarCreated{};
    unsigned taskbarCreatedCount{};
    Xaml::Hosting::DesktopWindowXamlSource source{nullptr};
    CompositionLayer composition;
    std::wofstream log;
};

PrototypeState* g_state{};

std::filesystem::path LogPath()
{
    wchar_t temp[MAX_PATH]{};
    GetTempPathW(ARRAYSIZE(temp), temp);
    return std::filesystem::path(temp) / L"JarvisGold-WinUI3-Prototype.log";
}

void Log(std::wstring const& message)
{
    if (!g_state || !g_state->log) return;
    SYSTEMTIME now{};
    GetLocalTime(&now);
    g_state->log << std::setfill(L'0') << std::setw(2) << now.wHour << L":"
                 << std::setw(2) << now.wMinute << L":" << std::setw(2) << now.wSecond
                 << L"  " << message << std::endl;
}

bool IsDesktopClass(HWND window)
{
    wchar_t name[64]{};
    GetClassNameW(window, name, ARRAYSIZE(name));
    return wcscmp(name, L"Progman") == 0 || wcscmp(name, L"WorkerW") == 0;
}

HWND FindLowestDesktopWindow(HWND self)
{
    HWND lowest{};
    for (HWND current = GetTopWindow(nullptr); current; current = GetWindow(current, GW_HWNDNEXT))
    {
        if (current != self && IsWindowVisible(current) && IsDesktopClass(current)) lowest = current;
    }
    return lowest;
}

void EnsureWorkerWExists()
{
    if (HWND progman = FindWindowW(L"Progman", nullptr))
    {
        SendNotifyMessageW(progman, 0x052C, 0, 0);
    }
}

void SendBehindNormalWindows(HWND window)
{
    HWND desktop = FindLowestDesktopWindow(window);
    SetWindowPos(window, desktop ? desktop : HWND_BOTTOM, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

bool IsBehindNormalWindows(HWND window)
{
    bool seenSelf = false;
    for (HWND current = GetTopWindow(nullptr); current; current = GetWindow(current, GW_HWNDNEXT))
    {
        if (current == window)
        {
            seenSelf = true;
            continue;
        }
        if (!seenSelf || !IsWindowVisible(current) || IsDesktopClass(current)) continue;
        LONG_PTR style = GetWindowLongPtrW(current, GWL_STYLE);
        LONG_PTR exStyle = GetWindowLongPtrW(current, GWL_EXSTYLE);
        if ((style & WS_CHILD) == 0 && (exStyle & WS_EX_TOOLWINDOW) == 0) return false;
    }
    return seenSelf;
}

void ResizeContent(PrototypeState& state)
{
    RECT client{};
    GetClientRect(state.host, &client);
    UINT width = static_cast<UINT>(std::max<LONG>(1, client.right));
    UINT height = static_cast<UINT>(std::max<LONG>(1, client.bottom));
    state.composition.Resize(width, height);
    if (state.source)
    {
        state.source.SiteBridge().MoveAndResize({0, 0, static_cast<int>(width), static_cast<int>(height)});
    }
}

void LogDiagnostics(PrototypeState& state)
{
    std::wostringstream line;
    line << L"host=" << state.host << L", island=" << state.island
         << L", parent-preserved=" << std::boolalpha
         << (state.island && GetParent(state.island) == state.host)
         << L", behind-normal-windows=" << IsBehindNormalWindows(state.host)
         << L", monitor-count=" << GetSystemMetrics(SM_CMONITORS)
         << L", dpi=" << GetDpiForWindow(state.host)
         << L", taskbar-created-count=" << state.taskbarCreatedCount;
    Log(line.str());
}

LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (g_state && message == g_state->taskbarCreated)
    {
        ++g_state->taskbarCreatedCount;
        EnsureWorkerWExists();
        SendBehindNormalWindows(window);
        Log(L"TaskbarCreated received; WorkerW and Z-order restored.");
        LogDiagnostics(*g_state);
        return 0;
    }

    switch (message)
    {
    case WM_SIZE:
        if (g_state) ResizeContent(*g_state);
        return 0;
    case WM_DPICHANGED:
        if (auto suggested = reinterpret_cast<RECT*>(lParam))
        {
            SetWindowPos(window, nullptr, suggested->left, suggested->top,
                         suggested->right - suggested->left, suggested->bottom - suggested->top,
                         SWP_NOZORDER | SWP_NOACTIVATE);
        }
        if (g_state) LogDiagnostics(*g_state);
        return 0;
    case WM_DISPLAYCHANGE:
        EnsureWorkerWExists();
        SendBehindNormalWindows(window);
        if (g_state) LogDiagnostics(*g_state);
        return 0;
    case WM_TIMER:
        if (wParam == kZOrderTimer) SendBehindNormalWindows(window);
        if (wParam == kDiagnosticTimer && g_state) LogDiagnostics(*g_state);
        return 0;
    case WM_CLOSE:
        DestroyWindow(window);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcW(window, message, wParam, lParam);
    }
}

int Run(HINSTANCE instance)
{
    init_apartment(apartment_type::single_threaded);
    auto dispatcher = Dispatching::DispatcherQueueController::CreateOnCurrentThread();
    auto application = make<JarvisIslandPrototype::implementation::App>();

    PrototypeState state;
    g_state = &state;
    state.log.open(LogPath(), std::ios::out | std::ios::trunc);
    Log(L"Prototype starting; production executable and sources are not loaded.");

    WNDCLASSEXW windowClass{sizeof(windowClass)};
    windowClass.hInstance = instance;
    windowClass.lpfnWndProc = WindowProc;
    windowClass.lpszClassName = kWindowClass;
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    if (!RegisterClassExW(&windowClass)) throw_last_error();

    state.host = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOREDIRECTIONBITMAP,
                                 kWindowClass, L"J.A.R.V.I.S Gold - WinUI 3 feasibility",
                                 WS_POPUP, 80, 80, 460, 360, nullptr, nullptr, instance, nullptr);
    if (!state.host) throw_last_error();
    state.taskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");

    if (!state.composition.Initialize(state.host))
    {
        Log(L"FAIL: premultiplied-alpha DirectComposition layer initialization failed.");
        return 2;
    }
    Log(L"PASS: DirectComposition swap chain uses premultiplied alpha on original HWND.");

    state.source = Xaml::Hosting::DesktopWindowXamlSource{};
    state.source.Initialize(GetWindowIdFromWindow(state.host));
    state.source.Content(make<JarvisIslandPrototype::implementation::MainPage>());
    state.island = GetWindowFromWindowId(state.source.SiteBridge().WindowId());
    if (!state.island || GetParent(state.island) != state.host)
    {
        Log(L"FAIL: DesktopWindowXamlSource child is not parented to original HWND.");
        return 3;
    }
    LONG_PTR childStyle = GetWindowLongPtrW(state.island, GWL_STYLE);
    SetWindowLongPtrW(state.island, GWL_STYLE, childStyle | WS_CHILD | WS_VISIBLE | WS_TABSTOP);
    Log(L"PASS: WinUI 3 island is hosted inside the original native HWND.");

    ResizeContent(state);
    EnsureWorkerWExists();
    ShowWindow(state.host, SW_SHOWNOACTIVATE);
    UpdateWindow(state.host);
    SendBehindNormalWindows(state.host);
    SetTimer(state.host, kZOrderTimer, 5000, nullptr);
    SetTimer(state.host, kDiagnosticTimer, 15000, nullptr);
    LogDiagnostics(state);

    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0)
    {
        if (!::ContentPreTranslateMessage(&message))
        {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }

    state.source.Close();
    dispatcher.ShutdownQueue();
    g_state = nullptr;
    return static_cast<int>(message.wParam);
}
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int)
{
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    try
    {
        return Run(instance);
    }
    catch (hresult_error const& error)
    {
        MessageBoxW(nullptr, error.message().c_str(), L"WinUI 3 feasibility prototype", MB_ICONERROR);
        return static_cast<int>(error.code().value);
    }
    catch (...)
    {
        MessageBoxW(nullptr, L"Unexpected prototype failure.",
                    L"WinUI 3 feasibility prototype", MB_ICONERROR);
        return 1;
    }
}
