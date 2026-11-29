#pragma once

#include <d3d11.h>
#include <d2d1_1.h>
#include <d2d1_1helper.h>
#include <dwrite.h>
#include <dcomp.h>
#include <wrl/client.h>

#include <string>

namespace jarvis {

// Owns the shared GPU/graphics infrastructure: D3D11 device, D2D device,
// DirectWrite factory (with the embedded Vazirmatn font) and the Direct
// Composition device used for per-pixel transparency on Windows 10/11.
class GraphicsDevice {
public:
    GraphicsDevice() = default;
    ~GraphicsDevice();

    GraphicsDevice(const GraphicsDevice&) = delete;
    GraphicsDevice& operator=(const GraphicsDevice&) = delete;

    // instance is used to load the embedded font resource (IDR_VAZIRMATN).
    bool Initialize(HINSTANCE instance);
    void Shutdown();

    ID2D1Device* D2DDevice() const { return d2dDevice_.Get(); }
    IDXGIDevice* DxgiDevice() const { return dxgiDevice_.Get(); }
    ID3D11Device* D3DDevice() const { return d3dDevice_.Get(); }
    IDCompositionDevice* CompositionDevice() const { return compDevice_.Get(); }
    IDWriteFactory* DWriteFactory() const { return dwriteFactory_.Get(); }
    IDWriteFactory5* DWriteFactory5() const { return dwriteFactory_.Get(); }

    // Creates a text format using the embedded Persian font when available,
    // falling back to Segoe UI. `size` is in DIPs.
    Microsoft::WRL::ComPtr<IDWriteTextFormat> CreateTextFormat(
        float size, DWRITE_TEXT_ALIGNMENT alignment = DWRITE_TEXT_ALIGNMENT_LEADING,
        DWRITE_READING_DIRECTION direction = DWRITE_READING_DIRECTION_RIGHT_TO_LEFT,
        DWRITE_WORD_WRAPPING wrapping = DWRITE_WORD_WRAPPING_NO_WRAP,
        DWRITE_PARAGRAPH_ALIGNMENT paragraph = DWRITE_PARAGRAPH_ALIGNMENT_CENTER,
        DWRITE_FONT_WEIGHT weight = DWRITE_FONT_WEIGHT_NORMAL);

private:
    bool InitGraphics3D();
    bool InitDirect2D();
    bool InitComposition();
    bool InitText(HINSTANCE instance);

    Microsoft::WRL::ComPtr<ID3D11Device> d3dDevice_;
    Microsoft::WRL::ComPtr<IDXGIDevice> dxgiDevice_;
    Microsoft::WRL::ComPtr<ID2D1Factory1> d2dFactory_;
    Microsoft::WRL::ComPtr<ID2D1Device> d2dDevice_;
    Microsoft::WRL::ComPtr<IDCompositionDevice> compDevice_;
    Microsoft::WRL::ComPtr<IDWriteFactory5> dwriteFactory_;
    Microsoft::WRL::ComPtr<IDWriteFontCollection1> fontCollection_;
    std::wstring fontFamily_;
    std::wstring tempFontPath_;
};

}  // namespace jarvis
