#include "dashboard_renderer.hpp"

#include <d2d1.h>

#include <cwchar>
#include <iterator>

#include "../models/persian_format.hpp"

namespace jarvis {
namespace {

// A restrained charcoal / metallic-gold palette for the terminal surface.
const D2D1_COLOR_F kCardBg  = D2D1::ColorF(0.025f, 0.032f, 0.045f, 0.98f);
const D2D1_COLOR_F kPanelBg = D2D1::ColorF(0.075f, 0.085f, 0.115f, 0.98f);
const D2D1_COLOR_F kBorder  = D2D1::ColorF(0.18f, 0.20f, 0.23f, 0.95f);
const D2D1_COLOR_F kTitle   = D2D1::ColorF(0.96f, 0.95f, 0.91f, 1.0f);
const D2D1_COLOR_F kLabel   = D2D1::ColorF(0.64f, 0.67f, 0.72f, 1.0f);
const D2D1_COLOR_F kValue   = D2D1::ColorF(0.92f, 0.93f, 0.94f, 1.0f);
const D2D1_COLOR_F kMuted   = D2D1::ColorF(0.47f, 0.51f, 0.57f, 1.0f);
const D2D1_COLOR_F kGold    = D2D1::ColorF(0.96f, 0.68f, 0.10f, 1.0f);
const D2D1_COLOR_F kGoldSoft = D2D1::ColorF(0.48f, 0.34f, 0.12f, 1.0f);
const D2D1_COLOR_F kUp      = D2D1::ColorF(0.24f, 0.72f, 0.52f, 1.0f);
const D2D1_COLOR_F kDown    = D2D1::ColorF(0.78f, 0.34f, 0.34f, 1.0f);
const D2D1_COLOR_F kDivider = D2D1::ColorF(0.18f, 0.20f, 0.23f, 0.68f);
const D2D1_COLOR_F kOk      = kUp;
const D2D1_COLOR_F kWarn    = D2D1::ColorF(0.82f, 0.61f, 0.22f, 1.0f);
const D2D1_COLOR_F kErr     = kDown;

constexpr float kWidthDip = 470.0f;
constexpr float kPadDip = 20.0f;
constexpr float kRadiusDip = 18.0f;
constexpr float kHeaderH = 58.0f;
constexpr float kFooterH = 42.0f;
constexpr float kSectionGap = 10.0f;

D2D1_RECT_F Rect(float x, float y, float w, float h) {
    return D2D1::RectF(x, y, x + w, y + h);
}

void FillPanel(ID2D1DeviceContext* ctx, const D2D1_RECT_F& rect,
               ID2D1SolidColorBrush* fill, ID2D1SolidColorBrush* border, float radius) {
    const auto rounded = D2D1::RoundedRect(rect, radius, radius);
    ctx->FillRoundedRectangle(rounded, fill);
    ctx->DrawRoundedRectangle(rounded, border, 1.0f);
}

}  // namespace

DashboardRenderer::DashboardRenderer(GraphicsDevice& device, CompositionSurface& surface)
    : device_(device), surface_(surface) {}

DashboardRenderer::~DashboardRenderer() = default;

bool DashboardRenderer::Initialize() {
    if (device_.DWriteFactory() == nullptr) return false;
    auto mk = [&](float size, DWRITE_TEXT_ALIGNMENT align,
                  DWRITE_PARAGRAPH_ALIGNMENT para,
                  Microsoft::WRL::ComPtr<IDWriteTextFormat>& out,
                  DWRITE_FONT_WEIGHT weight = DWRITE_FONT_WEIGHT_NORMAL) {
        out = device_.CreateTextFormat(size, align, DWRITE_READING_DIRECTION_RIGHT_TO_LEFT,
                                       DWRITE_WORD_WRAPPING_NO_WRAP, para, weight);
        return out != nullptr;
    };
    bool ok = true;
    ok &= mk(16.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, fmtTitle_, DWRITE_FONT_WEIGHT_SEMI_BOLD);
    ok &= mk(10.0f, DWRITE_TEXT_ALIGNMENT_TRAILING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, fmtHeaderMeta_);
    ok &= mk(12.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, fmtSection_, DWRITE_FONT_WEIGHT_SEMI_BOLD);
    ok &= mk(12.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, fmtLabel_);
    ok &= mk(15.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, fmtValue_);
    ok &= mk(26.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, fmtValueBig_, DWRITE_FONT_WEIGHT_BOLD);
    ok &= mk(10.0f, DWRITE_TEXT_ALIGNMENT_TRAILING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, fmtBadge_);
    ok &= mk(9.5f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, fmtFooter_);
    if (!ok || !surface_.EnsureSurface(8, 8)) return false;

    ID2D1DeviceContext* ctx = surface_.BeginFrame();
    if (!ctx) return false;
    auto makeBrush = [&](D2D1_COLOR_F color, Microsoft::WRL::ComPtr<ID2D1SolidColorBrush>& out) {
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
    brushes &= makeBrush(kGoldSoft, brushGoldSoft_);
    brushes &= makeBrush(kUp, brushUp_);
    brushes &= makeBrush(kDown, brushDown_);
    brushes &= makeBrush(kDivider, brushDivider_);
    brushes &= makeBrush(kOk, brushStatusOk_);
    brushes &= makeBrush(kWarn, brushStatusWarn_);
    brushes &= makeBrush(kErr, brushStatusErr_);
    brushes &= makeBrush(kPanelBg, brushBadgeBg_);
    surface_.EndFrame();
    return brushes;
}

float DashboardRenderer::ContentWidthDip() { return kWidthDip; }

void DashboardRenderer::SetSurfaceSize(int width, int height) {
    surfaceW_ = width;
    surfaceH_ = height;
}

void DashboardRenderer::Text(ID2D1DeviceContext* ctx, const wchar_t* text,
                             const Microsoft::WRL::ComPtr<IDWriteTextFormat>& fmt,
                             const D2D1_RECT_F& rect, ID2D1SolidColorBrush* brush) {
    if (!ctx || !fmt || !brush) return;
    const wchar_t* safe = text ? text : L"";
    ctx->DrawText(safe, static_cast<UINT32>(wcslen(safe)), fmt.Get(), rect, brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
}

bool DashboardRenderer::Render(const UiFrame& frame, float dpiScale) {
    if (!surface_.EnsureSurface(surfaceW_, surfaceH_)) return false;
    ID2D1DeviceContext* ctx = surface_.BeginFrame();
    if (!ctx) return false;
    // The accent is user-selectable without rebuilding the device resources.
    if (frame.theme == L"emerald") {
        brushGold_->SetColor(D2D1::ColorF(0.25f, 0.72f, 0.52f, 1.0f));
    } else if (frame.theme == L"blue") {
        brushGold_->SetColor(D2D1::ColorF(0.32f, 0.58f, 0.90f, 1.0f));
    } else {
        brushGold_->SetColor(kGold);
    }
    ctx->SetTransform(D2D1::Matrix3x2F::Scale(dpiScale, dpiScale));
    DrawCard(ctx, frame, dpiScale);
    return surface_.EndFrame();
}

void DashboardRenderer::DrawCard(ID2D1DeviceContext* ctx, const UiFrame& frame, float) {
    // The content determines the painted height, including filtered coin rows.
    const int coins = frame.showCoins ? 1 + frame.showCoinNim + frame.showCoinRob +
        frame.showCoinGhadim + frame.showCoinParsian + frame.showCoinArzesh + frame.showCoinHobab : 0;
    const float rows = float((coins + 1) / 2);
    const float height = ContentHeightDip(frame);

    auto panel = [&](float x, float y, float w, float h) {
        FillPanel(ctx, Rect(x,y,w,h), brushBadgeBg_.Get(), brushDivider_.Get(), 10);
    };
    auto write = [&](const std::wstring& value, const auto& font, const auto& ink,
                     float x, float y, float w, float h) {
        Text(ctx, value.c_str(), font, Rect(x,y,w,h), ink.Get());
    };
    auto price = [](double v, bool valid) {
        return valid && v > 0 ? FormatPricePersian(v) : std::wstring(L"—");
    };
    auto change = [&](double percent, bool valid, float x, float y, float w) {
        write(FormatChangeBadge(percent, valid), fmtBadge_,
              !valid ? brushMuted_ : percent < 0 ? brushDown_ : brushUp_, x,y,w,23);
    };

    FillPanel(ctx, Rect(1,1,kWidthDip-2,height-2), brushBg_.Get(), brushBorder_.Get(), 16);
    panel(20,18,62,32);
    write(L"تازه‌سازی",fmtLabel_,brushValue_,24,18,54,32);
    FillPanel(ctx,Rect(90,18,74,32),brushGold_.Get(),brushGold_.Get(),8);
    write(L"تنظیمات",fmtLabel_,brushBg_,95,18,64,32);
    write(L"J.A.R.V.I.S Gold",fmtTitle_,brushTitle_,185,12,265,25);
    write(frame.statusText,fmtFooter_,frame.connection == ConnectionState::Online ?
          brushUp_ : brushStatusWarn_,175,36,275,19);

    float y = 62;
    const auto& market = frame.snapshot;
    if (frame.showGold18) {
        panel(20,y,430,92);
        ctx->FillRoundedRectangle(D2D1::RoundedRect(Rect(443,y+18,3,56),2,2),brushGold_.Get());
        write(L"طلای ۱۸ عیار",fmtSection_,brushTitle_,174,y+8,254,22);
        write(price(market.gold.gold18,market.gold.valid),fmtValueBig_,brushGold_,168,y+29,260,38);
        write(L"تومان برای هر گرم",fmtFooter_,brushLabel_,170,y+66,258,19);
        write(L"تغییر ۲۴ ساعت",fmtSection_,brushLabel_,32,y+21,99,20);
        auto it = market.goldChanges.find("24h");
        bool valid = it != market.goldChanges.end() && it->second.available;
        change(valid ? it->second.percent : 0,valid,32,y+44,99);
        y += 100;
    }
    if (frame.showMesghal || frame.showOunce) {
        bool both = frame.showMesghal && frame.showOunce;
        auto quote = [&](float x, const wchar_t* label, double v) {
            float w = both ? 211 : 430;
            panel(x,y,w,52);
            write(label,fmtSection_,brushLabel_,x+12,y+3,w-24,21);
            write(price(v,market.gold.valid),fmtValue_,brushValue_,x+12,y+23,w-24,25);
        };
        if (frame.showMesghal) quote(both ? 239 : 20,L"مثقال طلا · تومان",market.gold.mesghal);
        if (frame.showOunce) quote(20,L"اونس جهانی · دلار",market.gold.ounce);
        y += 60;
    }
    if (coins) {
        write(L"بازار سکه · تومان",fmtSection_,brushGold_,228,y,222,25);
        if (market.coinOhlc.valid) {
            write(L"تغییر امامی",fmtFooter_,brushLabel_,89,y,68,25);
            change(market.coinOhlc.changePercent,true,20,y,65);
        }
        y += 30;
        const auto& c = market.coin;
        int index = 0;
        auto coin = [&](bool visible, const wchar_t* label, double v) {
            if (!visible) return;
            float x = index % 2 ? 20 : 239;
            float top = y + (index / 2) * 40;
            panel(x,top,211,35);
            write(label,fmtSection_,brushLabel_,x+115,top,85,35);
            write(price(v,c.valid),fmtValue_,brushValue_,x+8,top,103,35);
            ++index;
        };
        coin(true,L"امامی",c.coin);
        coin(frame.showCoinNim,L"نیم‌سکه",c.coinNim);
        coin(frame.showCoinRob,L"ربع‌سکه",c.coinRob);
        coin(frame.showCoinGhadim,L"طرح قدیم",c.coinGhadim);
        coin(frame.showCoinParsian,L"پارسیان",c.coinParsian);
        coin(frame.showCoinArzesh,L"ارزش سکه",c.coinArzesh);
        coin(frame.showCoinHobab,L"حباب سکه",c.coinHobab);
        y += rows * 40;
    }
    if (frame.showDollar) {
        const auto& d = market.dollar;
        panel(20,y,430,68);
        write(L"دلار آمریکا · تومان",fmtSection_,brushLabel_,247,y+5,190,22);
        write(price(d.price,d.valid),fmtValueBig_,brushValue_,247,y+26,190,37);
        change(market.dollarOhlc.changePercent,market.dollarOhlc.valid,33,y+6,170);
        write(L"بیشینه " + price(d.high,d.valid) + L"   کمینه " + price(d.low,d.valid),
              fmtFooter_,brushLabel_,30,y+34,208,22);
        y += 76;
    }
    write(frame.lastUpdateText,fmtFooter_,brushLabel_,211,y,239,30);
    wchar_t countdown[24]{};
    if (frame.nextRefreshSeconds >= 0)
        swprintf_s(countdown,L"%02d:%02d",frame.nextRefreshSeconds/60,frame.nextRefreshSeconds%60);
    write(frame.nextRefreshSeconds >= 0 ? L"تازه‌سازی بعدی  " + ToPersianDigits(countdown) :
          std::wstring(L"در حال دریافت"),fmtFooter_,brushLabel_,20,y,172,30);
}

}  // namespace jarvis
