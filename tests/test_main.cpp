// Lightweight console tests for the model/format layer (no Win32 UI).
// Run via CTest or `jarvis_gold_tests` after building.

#include <cassert>
#include <cmath>
#include <cstdio>
#include <string>

#include "../src/models/market_data_io.hpp"
#include "../src/models/persian_format.hpp"

using namespace jarvis;

namespace {

int failures = 0;

void Check(bool condition, const char* name) {
    if (condition) {
        std::printf("PASS  %s\n", name);
    } else {
        std::printf("FAIL  %s\n", name);
        ++failures;
    }
}

}  // namespace

int main() {
    // --- Persian price formatting ---
    Check(FormatPricePersian(26377025.0) == L"۲۶٬۳۷۷٬۰۲۵", "price grouping + digits");
    Check(FormatPricePersian(0.0) == L"۰", "zero price");
    Check(FormatPricePersian(-1234.0) == L"−۱٬۲۳۴", "negative price");
    Check(FormatPricePersian(123.6) == L"۱۲۴", "rounding");

    Check(FormatPercentPersian(2.1546) == L"۲٫۱۵", "percent two decimals");
    Check(FormatChangeBadge(1.5, true) == L"+۱٫۵۰٪", "positive badge");
    Check(FormatChangeBadge(-0.0175, true) == L"−۰٫۰۲٪", "negative badge");
    Check(FormatChangeBadge(0.0, false) == L"—", "unavailable badge");

    // --- Snapshot JSON round-trip ---
    MarketSnapshot snap;
    snap.gold = {26377025.0, 114260000.0, 3653.96, true};
    snap.coin = {268900000.0, 143500000.0, 0, 0, 0, 0, 0, true};
    snap.dollar = {297700.0, 299010.0, 293000.0, true};
    snap.goldChanges["24h"] = {556350.0, 2.1546, true};
    snap.dollarOhlc = {292890, 298905, 292890, 297700, 4810, 1.6422, true};
    snap.latestDataTime = "2026-11-27T22:00:18";
    snap.fetchedAtUtc = "2026-11-27T22:05:00";
    snap.hasAnyData = true;

    std::string json = SnapshotToJson(snap);
    MarketSnapshot back;
    Check(SnapshotFromJson(json, back), "snapshot json parse");
    Check(back.gold.gold18 == snap.gold.gold18, "gold18 round-trip");
    Check(back.coin.coin == snap.coin.coin, "coin round-trip");
    Check(back.dollar.price == snap.dollar.price, "dollar round-trip");
    Check(back.goldChanges.count("24h") == 1, "changes round-trip");
    Check(back.dollarOhlc.valid && std::fabs(back.dollarOhlc.changePercent - 1.6422) < 1e-6,
          "ohlc round-trip");
    Check(back.latestDataTime == snap.latestDataTime, "timestamp round-trip");
    Check(SnapshotFromJson("not json", back) == false, "invalid json rejected");

    // --- API timestamp -> local HH:MM ---
    std::string t = FormatApiTimeLocal("2026-11-27T22:00:18");
    Check(t.size() == 5 && t[2] == ':', "api time formatted HH:MM");

    if (failures == 0) {
        std::printf("All tests passed.\n");
        return 0;
    }
    std::printf("%d test(s) failed.\n", failures);
    return 1;
}
