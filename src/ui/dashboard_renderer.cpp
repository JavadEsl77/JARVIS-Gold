#include "dashboard_renderer.hpp"

#include <d2d1.h>

#include <cwchar>
#include <iterator>

#include "../models/persian_format.hpp"

namespace jarvis {
namespace {

// Palette — dark J.A.R.V.I.S identity with a gold accent.
const D2D1_COLOR_F kCardBg      = D2D1::ColorF(0.070f, 0.086f, 0.118f, 0.94f);
const D2D1_COLOR_F kBorder      = D2D1::ColorF(0.16f, 0.20f, 0.27f, 0.9f);
const D2D1_COLOR_F kTitle       = D2D1::ColorF(0.96f, 0.95f, 0.92f, 1.0f);
const D2D1_COLOR_F kLabel       = D2D1::ColorF(0.60f, 0.66f, 0.76f, 1.0f);
const D2D1_COLOR_F kValue       = D2D1::ColorF(0.91f, 0.93f, 0.96f, 1.0f);
const D2D1_COLOR_F kMuted       = D2D1::ColorF(0.45f, 0.50f, 0.60f, 1.0f);
const D2D1_COLOR_F kGold        = D2D1::ColorF(0.957f, 0.773f, 0.255f, 1.0f);  // #F4C541
const D2D1_COLOR_F kUp          = D2D1::ColorF(0.20f, 0.83f, 0.60f, 1.0f);   // #34D399
const D2D1_COLOR_F kDown        = D2D1::ColorF(0.96f, 0.44f, 0.44f, 1.0f);   // #F57171
const D2D1_COLOR_F kDivider     = D2D1::ColorF(0.16f, 0.20f, 0.27f, 0.55f);
const D2D1_COLOR_F kOk          = D2D1::ColorF(0.20f, 0.83f, 0.60f, 1.0f);
const D2D1_COLOR_F kWarn        = D2D1::ColorF(0.96f, 0.76f, 0.30f, 1.0f);
const D2D1_COLOR_F kErr         = D2D1::ColorF(0.96f, 0.44f, 0.44f, 1.0f);

constexpr float kWidthDip = 384.0f;
constexpr float kPadDip = 14.0f;
constexpr float kRadiusDip = 16.0f;
constexpr float kHeaderH = 50.0f;
constexpr float kRowH = 30.0f;
constexpr float kSectionGap = 6.0f;
constexpr float kFooterH = 46.0f;

D2D1_RECT_F Rect(float x, float y, float w, float h) {
    return D2D1::RectF(x, y, x + w, y + h);
}

// Returns badge brush color for a 24h change percent.
D2D1_COLOR_F ChangeColor(double percent, bool available) {
    if (!available) {
        return kMuted;
    }
    return percent >= 0.0 ? kUp : kDown;
}

}  // namespace

DashboardRenderer::DashboardRenderer(GraphicsDevice& device, CompositionSurface& surface)
    : device_(device), surface_(surface) {}

DashboardRenderer::~DashboardRenderer() = default;

bool DashboardRenderer::Initialize() {
    if (device_.DWriteFactory() == nullptr) {
        return false;
    }
    auto mk = [&](float size, DWRITE_TEXT_ALIGNMENT align,
                  DWRITE_PARAGRAPH_ALIGNMENT para,
                  Microsoft::WRL::ComPtr<IDWriteTextFormat>& out) {
        out = device_.CreateTextFormat(size, align, DWRITE_READING_DIRECTION_RIGHT_TO_LEFT,
                                       DWRITE_WORD_WRAPPING_NO_WRAP, para);
        return out != nullptr;
    };
    bool ok = true;
    ok &= mk(15.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, fmtTitle_);
    ok &= mk(10.5f, DWRITE_TEXT_ALIGNMENT_TRAILING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER,
             fmtHeaderMeta_);
    ok &= mk(11.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, fmtSection_);
    ok &= mk(12.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, fmtLabel_);
    ok &= mk(13.0f, DWRITE_TEXT_ALIGNMENT_TRAILING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, fmtValue_);
    ok &= mk(17.0f, DWRITE_TEXT_ALIGNMENT_TRAILING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER,
             fmtValueBig_);
    ok &= mk(10.5f, DWRITE_TEXT_ALIGNMENT_TRAILING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, fmtBadge_);
    ok &= mk(10.5f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, fmtFooter_);
    if (!ok) {
        return false;
    }
    // Section titles slightly bolder via weight is not available on the
    // shared factory path; a gold tint carries the hierarchy instead.

    // Brushes are device-bound; create them against a real (tiny) frame.
    if (!surface_.EnsureSurface(8, 8)) {
        return false;
    }
    ID2D1DeviceContext* ctx = surface_.BeginFrame();
    if (ctx == nullptr) {
        return false;
    }
    auto makeBrush = [&](D2D1_COLOR_F color,
                         Microsoft::WRL::ComPtr<ID2D1SolidColorBrush>& out) {
        return SUCCEEDED(ctx->CreateSolidColorBrush(color, out.ReleaseAndGetAddressOf()));
    };
    bool brushes = true;
    brushes &= makeBrush(kCardBg, brushBg_);
    brushes &= makeBrush(kBorder, brushBorder_);
    brushes &= makeBrush(kTitle, brushTitle_);
    brushes &= makeBrush(kLabel, brushLabel_);
    brushes &= makeBrush(kValue, brushValue_);
    brushes &= makeBrush(kMuted, brushMuted_);
    brushes &= makeBrush(kGold, brushGold_);
    brushes &= makeBrush(kUp, brushUp_);
    brushes &= makeBrush(kDown, brushDown_);
    brushes &= makeBrush(kDivider, brushDivider_);
    brushes &= makeBrush(kOk, brushStatusOk_);
    brushes &= makeBrush(kWarn, brushStatusWarn_);
    brushes &= makeBrush(kErr, brushStatusErr_);
    brushes &= makeBrush(D2D1::ColorF(0.96f, 0.76f, 0.30f, 0.14f), brushBadgeBg_);
    surface_.EndFrame();
    return brushes;
}

float DashboardRenderer::ContentWidthDip() {
    return kWidthDip;
}

float DashboardRenderer::ContentHeightDip() {
    // Keep in sync with DrawCard: header + three titled sections + footer.
    float h = kPadDip + kHeaderH;
    h += 26.0f + 3.0f * kRowH + kSectionGap;              // طلا
    h += 26.0f + 4.0f * 44.0f + 18.0f + kSectionGap;      // سکه (grid + ohlc hint)
    h += 26.0f + 2.0f * kRowH + kSectionGap;              // دلار
    h += kFooterH + kPadDip;
    return h;
}

void DashboardRenderer::SetSurfaceSize(int width, int height) {
    surfaceW_ = width;
    surfaceH_ = height;
}

void DashboardRenderer::Text(ID2D1DeviceContext* ctx, const wchar_t* text,
                             const Microsoft::WRL::ComPtr<IDWriteTextFormat>& fmt,
                             const D2D1_RECT_F& rect, ID2D1SolidColorBrush* brush) {
    if (ctx == nullptr || fmt == nullptr || brush == nullptr) {
        return;
    }
    ctx->DrawText(text ? text : L"", static_cast<UINT32>(wcslen(text ? text : L"")), fmt.Get(),
                  rect, brush);
}

bool DashboardRenderer::Render(const UiFrame& frame, float dpiScale) {
    if (!surface_.EnsureSurface(surfaceW_, surfaceH_)) {
        return false;
    }
    ID2D1DeviceContext* ctx = surface_.BeginFrame();
    if (ctx == nullptr) {
        return false;
    }
    ctx->SetTransform(D2D1::Matrix3x2F::Scale(dpiScale, dpiScale));
    DrawCard(ctx, frame, dpiScale);
    return surface_.EndFrame();
}

void DashboardRenderer::DrawCard(ID2D1DeviceContext* ctx, const UiFrame& frame, float) {
    const float W = kWidthDip;
    const float H = ContentHeightDip();
    const D2D1_RECT_F card = Rect(0, 0, W, H);
    const D2D1_ROUNDED_RECT rounded = D2D1::RoundedRect(card, kRadiusDip, kRadiusDip);

    ctx->FillRoundedRectangle(rounded, brushBg_.Get());
    ctx->DrawRoundedRectangle(rounded, brushBorder_.Get(), 1.0f);

    // Thin gold accent line under the header.
    ctx->DrawLine(D2D1::Point2F(kPadDip, kHeaderH - 8.0f),
                  D2D1::Point2F(W - kPadDip, kHeaderH - 8.0f), brushGold_.Get(), 1.0f);

    float y = kPadDip + 4.0f;
    DrawHeader(ctx, frame, y);
    y += kHeaderH;

    DrawSectionTitle(ctx, L"طلا", y);
    auto goldChange = [&](const char* key) -> const Change* {
        auto it = frame.snapshot.goldChanges.find(key);
        return it == frame.snapshot.goldChanges.end() ? nullptr : &it->second;
    };
    DrawQuoteRow(ctx, L"طلای ۱۸ عیار", frame.snapshot.gold.gold18, L"تومان",
                 goldChange("24h"), y);
    y += kRowH;
    DrawQuoteRow(ctx, L"مثقال طلا", frame.snapshot.gold.mesghal, L"تومان", nullptr, y);
    y += kRowH;
    DrawQuoteRow(ctx, L"انس جهانی", frame.snapshot.gold.ounce, L"USD/oz", nullptr, y);
    y += kRowH + kSectionGap;

    DrawSectionTitle(ctx, L"سکه", y);
    DrawCoinGrid(ctx, frame, y);
    y += 4.0f * 44.0f + 18.0f + kSectionGap;

    DrawSectionTitle(ctx, L"دلار", y);
    DrawDollarSection(ctx, frame, y);
    y += 2.0f * kRowH + kSectionGap;

    DrawFooter(ctx, frame, H - kPadDip - kFooterH, H - kPadDip - kFooterH);
}

void DashboardRenderer::DrawHeader(ID2D1DeviceContext* ctx, const UiFrame& frame, float y) {
    const float W = kWidthDip;
    // Status dot at the top-right (RTL start).
    D2D1_COLOR_F dotColor = kWarn;
    switch (frame.connection) {
        case ConnectionState::Online: dotColor = kOk; break;
        case ConnectionState::Error:  dotColor = kErr; break;
        case ConnectionState::Stale:  dotColor = kWarn; break;
        case ConnectionState::Connecting: dotColor = kWarn; break;
    }
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> dot;
    ctx->CreateSolidColorBrush(dotColor, dot.ReleaseAndGetAddressOf());
    ctx->FillEllipse(D2D1::Ellipse(D2D1::Point2F(W - kPadDip - 6.0f, y + 12.0f), 4.5f, 4.5f),
                     dot.Get());

    // Title, right-aligned ending before the dot.
    Text(ctx, L"J.A.R.V.I.S Gold", fmtTitle_,
         Rect(kPadDip + 70.0f, y + 2.0f, W - kPadDip - 24.0f - (kPadDip + 70.0f), 24.0f),
         brushTitle_.Get());

    // Last-update / status meta at the left edge of the header.
    std::wstring meta = frame.lastUpdateText;
    if (frame.fromCache) {
        meta += L"  •  آفلاین";
    }
    Text(ctx, meta.c_str(), fmtHeaderMeta_, Rect(kPadDip, y + 6.0f, W * 0.55f, 16.0f),
         brushMuted_.Get());
}

void DashboardRenderer::DrawSectionTitle(ID2D1DeviceContext* ctx, const wchar_t* title,
                                         float& y) {
    const float W = kWidthDip;
    Text(ctx, title, fmtSection_, Rect(W - kPadDip - 120.0f, y, 120.0f, 18.0f),
         brushGold_.Get());
    ctx->DrawLine(D2D1::Point2F(kPadDip, y + 22.0f), D2D1::Point2F(W - kPadDip, y + 22.0f),
                  brushDivider_.Get(), 1.0f);
    y += 26.0f;
}

void DashboardRenderer::DrawQuoteRow(ID2D1DeviceContext* ctx, const wchar_t* label, double value,
                                     const wchar_t* unit, const Change* change24h, float& y) {
    const float W = kWidthDip;
    const float rowW = W - 2.0f * kPadDip;
    const D2D1_RECT_F row = Rect(kPadDip, y, rowW, kRowH);

    // Label on the right (RTL leading).
    Text(ctx, label, fmtLabel_, Rect(row.right - 150.0f, y + 2.0f, 150.0f, 20.0f),
         brushLabel_.Get());

    // Value, left of the label.
    std::wstring valueText = FormatPricePersian(value);
    if (unit != nullptr && unit[0] != L'\0') {
        valueText += L" ";
        valueText += unit;
    }
    Text(ctx, valueText.c_str(), fmtValue_, Rect(row.left + 4.0f, y + 1.0f, 190.0f, 22.0f),
         brushValue_.Get());

    // 24h change badge at the far left.
    if (change24h != nullptr && change24h->available) {
        std::wstring badge = FormatChangeBadge(change24h->percent, true);
        ID2D1SolidColorBrush* badgeBrush =
            change24h->percent >= 0.0 ? brushUp_.Get() : brushDown_.Get();
        Text(ctx, badge.c_str(), fmtBadge_, Rect(row.left, y + 8.0f, 70.0f, 16.0f), badgeBrush);
    }
    (void)row;
}

void DashboardRenderer::DrawCoinGrid(ID2D1DeviceContext* ctx, const UiFrame& frame, float& y) {
    const auto& c = frame.snapshot.coin;
    struct Item {
        const wchar_t* label;
        double value;
        bool valid;
    };
    const Item items[] = {
        {L"سکه امامی", c.coin, c.valid},
        {L"نیم سکه", c.coinNim, c.valid},
        {L"ربع سکه", c.coinRob, c.valid},
        {L"سکه قدیم", c.coinGhadim, c.valid},
        {L"سکه پارسیان", c.coinParsian, c.valid},
        {L"سکه ارزشی", c.coinArzesh, c.valid},
        {L"سکه حباب", c.coinHobab, c.valid},
    };
    const float W = kWidthDip;
    const float colW = (W - 2.0f * kPadDip) / 2.0f;
    const float startY = y;

    for (size_t i = 0; i < std::size(items); ++i) {
        const float col = static_cast<float>(i % 2);
        const float rowIdx = static_cast<float>(i / 2);
        const float x = kPadDip + col * colW;
        const float iy = startY + rowIdx * 44.0f;

        // Right column reads first in RTL; mirror column order so the first
        // item sits at the right edge.
        const float rx = (col == 0.0f) ? (W - kPadDip - colW) : kPadDip;

        Text(ctx, items[i].label, fmtLabel_, Rect(rx, iy, colW - 8.0f, 16.0f), brushLabel_.Get());
        std::wstring v = items[i].valid ? FormatPricePersian(items[i].value) : std::wstring(L"—");
        Text(ctx, v.c_str(), fmtValue_, Rect(rx, iy + 17.0f, colW - 8.0f, 22.0f),
             items[i].valid ? brushValue_.Get() : brushMuted_.Get());
        (void)x;
    }
    // Coin OHLC 24h change as a small footer hint inside the section.
    if (frame.snapshot.coinOhlc.valid) {
        std::wstring badge =
            FormatChangeBadge(frame.snapshot.coinOhlc.changePercent, true);
        Text(ctx, (L"امامی ۲۴س: " + badge).c_str(), fmtBadge_,
             Rect(kPadDip, startY + 4.0f * 44.0f, W - 2.0f * kPadDip, 14.0f), brushMuted_.Get());
    }
}

void DashboardRenderer::DrawDollarSection(ID2D1DeviceContext* ctx, const UiFrame& frame,
                                          float& y) {
    const auto& d = frame.snapshot.dollar;
    const float W = kWidthDip;
    const float rowW = W - 2.0f * kPadDip;

    // Row 1: price + badge
    Text(ctx, L"دلار", fmtLabel_, Rect(W - kPadDip - 150.0f, y + 2.0f, 150.0f, 20.0f),
         brushLabel_.Get());
    std::wstring price = d.valid ? FormatPricePersian(d.price) + L" تومان" : std::wstring(L"—");
    Text(ctx, price.c_str(), fmtValue_, Rect(kPadDip + 4.0f, y + 1.0f, 190.0f, 22.0f),
         brushValue_.Get());
    if (frame.snapshot.dollarOhlc.valid) {
        std::wstring badge =
            FormatChangeBadge(frame.snapshot.dollarOhlc.changePercent, true);
        ID2D1SolidColorBrush* badgeBrush = frame.snapshot.dollarOhlc.changePercent >= 0.0
                                               ? brushUp_.Get()
                                               : brushDown_.Get();
        Text(ctx, badge.c_str(), fmtBadge_, Rect(kPadDip, y + 8.0f, 70.0f, 16.0f), badgeBrush);
    }
    y += kRowH;

    // Row 2: high / low
    std::wstring hl;
    if (d.valid && d.high > 0.0 && d.low > 0.0) {
        hl = L"بالاترین: " + FormatPricePersian(d.high) + L"  •  پایین‌ترین: " +
             FormatPricePersian(d.low);
    } else {
        hl = L"—";
    }
    Text(ctx, hl.c_str(), fmtFooter_, Rect(kPadDip, y + 4.0f, rowW, 18.0f), brushMuted_.Get());
    y += kRowH;
}

void DashboardRenderer::DrawFooter(ID2D1DeviceContext* ctx, const UiFrame& frame, float y,
                                   float bottom) {
    const float W = kWidthDip;
    (void)bottom;
    // Status line: connection state + error detail.
    ID2D1SolidColorBrush* statusBrush = brushStatusOk_.Get();
    switch (frame.connection) {
        case ConnectionState::Online: statusBrush = brushStatusOk_.Get(); break;
        case ConnectionState::Stale:  statusBrush = brushStatusWarn_.Get(); break;
        case ConnectionState::Error:  statusBrush = brushStatusErr_.Get(); break;
        case ConnectionState::Connecting: statusBrush = brushStatusWarn_.Get(); break;
    }
    Text(ctx, frame.statusText.c_str(), fmtFooter_, Rect(kPadDip, y + 2.0f, W * 0.62f, 16.0f),
         statusBrush);

    // Countdown to next refresh.
    if (frame.nextRefreshSeconds >= 0) {
        int m = frame.nextRefreshSeconds / 60;
        int s = frame.nextRefreshSeconds % 60;
        wchar_t buf[32];
        swprintf_s(buf, L"بروزرسانی بعدی: %02d:%02d", m, s);
        Text(ctx, buf, fmtFooter_, Rect(W - kPadDip - 150.0f, y + 2.0f, 150.0f, 16.0f),
             brushMuted_.Get());
    }
}

}  // namespace jarvis
