#pragma once

#include <string>

namespace jarvis {

// Persian-friendly number formatting used by the widget UI.
// Prices are shown with Persian digits and the Arabic thousands
// separator "٬"; percentages use two decimals and the sign is
// prepended explicitly so callers control color/badge text.

// "26377025" -> "۲۶٬۳۷۷٬۰۲۵"  (rounded to integer)
std::wstring FormatPricePersian(double value);

// "2.1546" -> "۲٫۱۵" — two decimals, Persian decimal separator "٫"
std::wstring FormatPercentPersian(double percent, int decimals = 2);

// "+۲٫۱۵٪" / "−۰٫۰۲٪" badge text; returns "—" when unavailable.
std::wstring FormatChangeBadge(double percent, bool available);

// "14:32" style local time -> Persian digits "۱۴:۳۲"
std::wstring ToPersianDigits(const std::wstring& input);

}  // namespace jarvis
