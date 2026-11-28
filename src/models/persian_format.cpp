#include "persian_format.hpp"

#include <cmath>
#include <cstdio>
#include <cwchar>

namespace jarvis {
namespace {

wchar_t ToFaDigit(wchar_t c) {
    if (c >= L'0' && c <= L'9') {
        return static_cast<wchar_t>(0x06F0 + (c - L'0'));
    }
    return c;
}

// Groups an integer string with the Persian thousands separator.
std::wstring GroupThousands(const std::wstring& digits) {
    std::wstring out;
    int count = 0;
    for (auto it = digits.rbegin(); it != digits.rend(); ++it) {
        if (count == 3) {
            out.push_back(L'٬');
            count = 0;
        }
        out.push_back(*it);
        ++count;
    }
    return std::wstring(out.rbegin(), out.rend());
}

}  // namespace

std::wstring FormatPricePersian(double value) {
    if (!std::isfinite(value)) {
        return L"—";
    }
    long long rounded = std::llround(value);
    bool negative = rounded < 0;
    unsigned long long mag = negative ? 0ULL - static_cast<unsigned long long>(rounded)
                                      : static_cast<unsigned long long>(rounded);
    wchar_t buf[32];
    swprintf_s(buf, L"%llu", mag);
    std::wstring digits;
    for (const wchar_t* p = buf; *p; ++p) {
        digits.push_back(ToFaDigit(*p));
    }
    std::wstring grouped = GroupThousands(digits);
    return negative ? L"−" + grouped : grouped;
}

std::wstring FormatPercentPersian(double percent, int decimals) {
    wchar_t buf[64];
    swprintf_s(buf, L"%.*f", decimals, percent);
    std::wstring s(buf);
    // Convert ASCII digits, '.' -> '٫', keep '-' for the caller.
    for (auto& c : s) {
        if (c == L'.') {
            c = L'٫';
        } else {
            c = ToFaDigit(c);
        }
    }
    return s;
}

std::wstring FormatChangeBadge(double percent, bool available) {
    if (!available || !std::isfinite(percent)) {
        return L"—";
    }
    std::wstring sign = percent >= 0.0 ? L"+" : L"−";
    // FormatPercentPersian keeps the ASCII '-' inside; strip it and use our
    // own sign character so the badge reads uniformly.
    std::wstring body = FormatPercentPersian(std::fabs(percent));
    return sign + body + L"٪";
}

std::wstring ToPersianDigits(const std::wstring& input) {
    std::wstring out = input;
    for (auto& c : out) {
        c = ToFaDigit(c);
    }
    return out;
}

}  // namespace jarvis
