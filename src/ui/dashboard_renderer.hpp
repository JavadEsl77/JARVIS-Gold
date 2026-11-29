#pragma once

#include <d2d1_1.h>
#include <wrl/client.h>

#include "../models/market_data.hpp"
#include "composition_surface.hpp"
#include "graphics_device.hpp"

namespace jarvis {

// Everything the renderer needs for one frame, prepared by the app layer.
struct UiFrame {
    MarketSnapshot snapshot;
    ConnectionState connection = ConnectionState::Connecting;
    std::wstring statusText;        // e.g. error description or "OK"
    std::wstring lastUpdateText;    // localized "last update" string
    int nextRefreshSeconds = -1;    // countdown; <0 hides it
    bool fromCache = false;         // showing persisted last-good data
    std::wstring theme = L"gold";
    bool showGold18 = true;
    bool showMesghal = true;
    bool showOunce = true;
    bool showCoins = true;
    bool showDollar = true;
    bool showCoinNim = true;
    bool showCoinRob = true;
    bool showCoinGhadim = true;
    bool showCoinParsian = true;
    bool showCoinArzesh = true;
    bool showCoinHobab = true;
};

// Draws the J.A.R.V.I.S Gold market card with Direct2D/DirectWrite.
// All coordinates are in DIPs; the renderer applies the DPI scale itself.
class DashboardRenderer {
public:
    DashboardRenderer(GraphicsDevice& device, CompositionSurface& surface);
    ~DashboardRenderer();

    // Creates text formats. Call once after GraphicsDevice::Initialize.
    bool Initialize();

    // Physical pixel size of the swapchain surface.
    void SetSurfaceSize(int width, int height);

    // Current content height in DIPs (constant for the fixed layout).
    template<class Preferences>
    static float ContentHeightDip(const Preferences& p) {
        const int coins = p.showCoins ? 1 + p.showCoinNim + p.showCoinRob + p.showCoinGhadim +
            p.showCoinParsian + p.showCoinArzesh + p.showCoinHobab : 0;
        return float(102 + (p.showGold18 ? 100 : 0) + (p.showMesghal || p.showOunce ? 60 : 0) +
                     (coins ? 30 + ((coins + 1) / 2) * 40 : 0) + (p.showDollar ? 76 : 0));
    }
    static float ContentWidthDip();

    // Renders one frame. Returns false if the frame could not be presented.
    bool Render(const UiFrame& frame, float dpiScale);

private:
    void DrawCard(ID2D1DeviceContext* ctx, const UiFrame& frame, float dpi);
    void DrawHeader(ID2D1DeviceContext* ctx, const UiFrame& frame, float y);
    void DrawSectionTitle(ID2D1DeviceContext* ctx, const wchar_t* title, float& y);
    void DrawQuoteRow(ID2D1DeviceContext* ctx, const wchar_t* label, double value,
                      const wchar_t* unit, const Change* change24h, float& y);
    void DrawCoinGrid(ID2D1DeviceContext* ctx, const UiFrame& frame, float& y);
    void DrawDollarSection(ID2D1DeviceContext* ctx, const UiFrame& frame, float& y);
    void DrawFooter(ID2D1DeviceContext* ctx, const UiFrame& frame, float y, float bottom);

    void Text(ID2D1DeviceContext* ctx, const wchar_t* text,
              const Microsoft::WRL::ComPtr<IDWriteTextFormat>& fmt, const D2D1_RECT_F& rect,
              ID2D1SolidColorBrush* brush);

    GraphicsDevice& device_;
    CompositionSurface& surface_;

    Microsoft::WRL::ComPtr<IDWriteTextFormat> fmtTitle_;
    Microsoft::WRL::ComPtr<IDWriteTextFormat> fmtHeaderMeta_;
    Microsoft::WRL::ComPtr<IDWriteTextFormat> fmtSection_;
    Microsoft::WRL::ComPtr<IDWriteTextFormat> fmtLabel_;
    Microsoft::WRL::ComPtr<IDWriteTextFormat> fmtValue_;
    Microsoft::WRL::ComPtr<IDWriteTextFormat> fmtValueBig_;
    Microsoft::WRL::ComPtr<IDWriteTextFormat> fmtBadge_;
    Microsoft::WRL::ComPtr<IDWriteTextFormat> fmtFooter_;

    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brushBg_;
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brushBorder_;
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brushTitle_;
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brushLabel_;
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brushValue_;
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brushMuted_;
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brushGold_;
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brushGoldSoft_;
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brushUp_;
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brushDown_;
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brushDivider_;
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brushStatusOk_;
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brushStatusWarn_;
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brushStatusErr_;
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brushBadgeBg_;

    int surfaceW_ = 0;
    int surfaceH_ = 0;
};

}  // namespace jarvis
