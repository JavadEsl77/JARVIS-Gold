#include "market_data_io.hpp"

#include <nlohmann/json.hpp>

#include <cstdio>
#include <cwchar>
#include <windows.h>

namespace jarvis {
namespace {

using nlohmann::json;

void PutOpt(json& j, const char* key, double value, bool valid) {
    if (valid) {
        j[key] = value;
    }
}

double GetNum(const json& j, const char* key) {
    auto it = j.find(key);
    if (it == j.end() || it->is_null()) {
        return 0.0;
    }
    if (it->is_number()) {
        return it->get<double>();
    }
    if (it->is_string()) {
        try {
            return std::stod(it->get<std::string>());
        } catch (...) {
            return 0.0;
        }
    }
    return 0.0;
}

void ReadOhlc(const json& j, Ohlc& out) {
    if (!j.is_object()) {
        return;
    }
    out.open = GetNum(j, "open");
    out.high = GetNum(j, "high");
    out.low = GetNum(j, "low");
    out.close = GetNum(j, "close");
    out.changeAmount = j.contains("changeAmount") ? GetNum(j, "changeAmount") : out.close - out.open;
    out.changePercent = j.contains("changePercent") ? GetNum(j, "changePercent") : 0.0;
    out.valid = true;
}

void ReadChange(const json& j, Change& out) {
    if (!j.is_object()) {
        return;
    }
    out.price = GetNum(j, "price");
    out.percent = GetNum(j, "percent");
    out.available = j.value("available", true);
}

json OhlcToJson(const Ohlc& o) {
    return {{"open", o.open},       {"high", o.high},   {"low", o.low},
            {"close", o.close},     {"changeAmount", o.changeAmount},
            {"changePercent", o.changePercent}, {"valid", o.valid}};
}

}  // namespace

std::string SnapshotToJson(const MarketSnapshot& s) {
    json j;
    j["gold"] = {{"gold18", s.gold.gold18}, {"mesghal", s.gold.mesghal},
                 {"ounce", s.gold.ounce},   {"valid", s.gold.valid}};
    j["coin"] = {{"coin", s.coin.coin},         {"coinNim", s.coin.coinNim},
                 {"coinRob", s.coin.coinRob},   {"coinGhadim", s.coin.coinGhadim},
                 {"coinParsian", s.coin.coinParsian},
                 {"coinArzesh", s.coin.coinArzesh}, {"coinHobab", s.coin.coinHobab},
                 {"valid", s.coin.valid}};
    j["dollar"] = {{"price", s.dollar.price}, {"high", s.dollar.high},
                   {"low", s.dollar.low},     {"valid", s.dollar.valid}};

    json changes = json::object();
    for (const auto& [k, v] : s.goldChanges) {
        changes[k] = {{"price", v.price}, {"percent", v.percent}, {"available", v.available}};
    }
    j["goldChanges"] = changes;
    j["ohlc"] = {{"gold18", OhlcToJson(s.gold18Ohlc)},   {"mesghal", OhlcToJson(s.mesghalOhlc)},
                 {"coin", OhlcToJson(s.coinOhlc)},       {"dollar", OhlcToJson(s.dollarOhlc)}};
    j["latestDataTime"] = s.latestDataTime;
    j["fetchedAtUtc"] = s.fetchedAtUtc;
    j["hasAnyData"] = s.hasAnyData;
    return j.dump();
}

bool SnapshotFromJson(const std::string& text, MarketSnapshot& s) {
    json j;
    try {
        j = json::parse(text);
    } catch (...) {
        return false;
    }
    if (!j.is_object()) {
        return false;
    }

    if (j.contains("gold") && j["gold"].is_object()) {
        const auto& g = j["gold"];
        s.gold.gold18 = GetNum(g, "gold18");
        s.gold.mesghal = GetNum(g, "mesghal");
        s.gold.ounce = GetNum(g, "ounce");
        s.gold.valid = g.value("valid", false);
    }
    if (j.contains("coin") && j["coin"].is_object()) {
        const auto& c = j["coin"];
        s.coin.coin = GetNum(c, "coin");
        s.coin.coinNim = GetNum(c, "coinNim");
        s.coin.coinRob = GetNum(c, "coinRob");
        s.coin.coinGhadim = GetNum(c, "coinGhadim");
        s.coin.coinParsian = GetNum(c, "coinParsian");
        s.coin.coinArzesh = GetNum(c, "coinArzesh");
        s.coin.coinHobab = GetNum(c, "coinHobab");
        s.coin.valid = c.value("valid", false);
    }
    if (j.contains("dollar") && j["dollar"].is_object()) {
        const auto& d = j["dollar"];
        s.dollar.price = GetNum(d, "price");
        s.dollar.high = GetNum(d, "high");
        s.dollar.low = GetNum(d, "low");
        s.dollar.valid = d.value("valid", false);
    }
    if (j.contains("goldChanges") && j["goldChanges"].is_object()) {
        for (auto it = j["goldChanges"].begin(); it != j["goldChanges"].end(); ++it) {
            Change c;
            ReadChange(it.value(), c);
            s.goldChanges[it.key()] = c;
        }
    }
    if (j.contains("ohlc") && j["ohlc"].is_object()) {
        const auto& o = j["ohlc"];
        if (o.contains("gold18")) ReadOhlc(o["gold18"], s.gold18Ohlc);
        if (o.contains("mesghal")) ReadOhlc(o["mesghal"], s.mesghalOhlc);
        if (o.contains("coin")) ReadOhlc(o["coin"], s.coinOhlc);
        if (o.contains("dollar")) ReadOhlc(o["dollar"], s.dollarOhlc);
    }
    s.latestDataTime = j.value("latestDataTime", std::string{});
    s.fetchedAtUtc = j.value("fetchedAtUtc", std::string{});
    s.hasAnyData = j.value("hasAnyData", false);
    return s.hasAnyData;
}

std::string FormatApiTimeLocal(const std::string& isoUtc) {
    if (isoUtc.size() < 19) {
        return isoUtc;
    }
    // Parse "YYYY-MM-DDTHH:MM:SS" as UTC and convert to local time.
    int y, mo, d, h, mi, se;
    if (sscanf_s(isoUtc.c_str(), "%d-%d-%dT%d:%d:%d", &y, &mo, &d, &h, &mi, &se) != 6) {
        return isoUtc;
    }
    SYSTEMTIME utc{};
    utc.wYear = static_cast<WORD>(y);
    utc.wMonth = static_cast<WORD>(mo);
    utc.wDay = static_cast<WORD>(d);
    utc.wHour = static_cast<WORD>(h);
    utc.wMinute = static_cast<WORD>(mi);
    utc.wSecond = static_cast<WORD>(se);
    FILETIME ft{};
    if (!SystemTimeToFileTime(&utc, &ft)) {
        return isoUtc;
    }
    FILETIME localFt{};
    FileTimeToLocalFileTime(&ft, &localFt);
    SYSTEMTIME local{};
    FileTimeToSystemTime(&localFt, &local);
    wchar_t buf[16];
    swprintf_s(buf, L"%02d:%02d", local.wHour, local.wMinute);
    // Convert to UTF-8 for the std::string API used across the app.
    char out[16];
    size_t converted = 0;
    wcstombs_s(&converted, out, buf, sizeof(out));
    return std::string(out, converted > 0 ? converted - 1 : 0);
}

}  // namespace jarvis
