#pragma once

#include <d2d1_1.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

#include "graphics_device.hpp"

namespace jarvis {

// A DirectComposition-backed swapchain surface bound to a window. Gives
// per-pixel alpha transparency (rounded corners, soft shadow-free card)
// without WS_EX_LAYERED, which is required for WS_EX_NOREDIRECTIONBITMAP
// windows on Windows 10/11.
class CompositionSurface {
public:
    CompositionSurface() = default;
    ~CompositionSurface();

    CompositionSurface(const CompositionSurface&) = delete;
    CompositionSurface& operator=(const CompositionSurface&) = delete;

    bool Initialize(GraphicsDevice& device);
    void Shutdown();

    bool BindWindow(HWND window);
    void UnbindWindow();

    // Ensures the swapchain matches the given physical pixel size.
    bool EnsureSurface(int width, int height);

    // Begins a frame: returns the D2D device context with a transparent
    // clear already applied. Call EndFrame() when done drawing.
    ID2D1DeviceContext* BeginFrame();
    bool EndFrame();  // Present + commit; false on device loss

    int Width() const { return surfaceWidth_; }
    int Height() const { return surfaceHeight_; }

private:
    GraphicsDevice* device_ = nullptr;
    Microsoft::WRL::ComPtr<ID2D1DeviceContext> context_;
    Microsoft::WRL::ComPtr<IDXGISwapChain1> swapChain_;
    Microsoft::WRL::ComPtr<ID2D1Bitmap1> targetBitmap_;
    Microsoft::WRL::ComPtr<IDCompositionTarget> target_;
    Microsoft::WRL::ComPtr<IDCompositionVisual> visual_;
    Microsoft::WRL::ComPtr<IDCompositionEffectGroup> effectGroup_;
    int surfaceWidth_ = 0;
    int surfaceHeight_ = 0;
};

}  // namespace jarvis
