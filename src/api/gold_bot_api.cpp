#include "gold_bot_api.hpp"

#include <nlohmann/json.hpp>

#include <windows.h>
#include <winhttp.h>

#include <cstdio>
#include <iterator>
#include <stdexcept>
#include <utility>
#include <vector>

namespace jarvis {
namespace {

using nlohmann::json;

std::string WideToUtf8(const std::wstring& w) {
    if (w.empty()) {
        return {};
    }
    int len = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0,
                                  nullptr, nullptr);
    std::string out(static_cast<size_t>(len), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), out.data(), len,
                        nullptr, nullptr);
    return out;
}

std::wstring Utf8ToWide(const std::string& s) {
    if (s.empty()) {
        return {};
    }
    int len = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring out(static_cast<size_t>(len), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), out.data(), len);
    return out;
}

struct ParsedUrl {
    std::wstring host;
    INTERNET_PORT port = INTERNET_DEFAULT_HTTPS_PORT;
    std::wstring path;  // "/api/..."
    bool secure = true;
};

ParsedUrl CrackBaseUrl(const std::string& baseUrl, const std::string& pathAndQuery) {
    std::string full = baseUrl;
    if (!full.empty() && full.back() == '/') {
        full.pop_back();
    }
    full += pathAndQuery.empty() ? "/" : pathAndQuery;

    std::wstring wfull = Utf8ToWide(full);
    URL_COMPONENTS uc{};
    uc.dwStructSize = sizeof(uc);
    wchar_t host[256]{};
    wchar_t path[2048]{};
    uc.lpszHostName = host;
    uc.dwHostNameLength = static_cast<DWORD>(std::size(host));
    uc.lpszUrlPath = path;
    uc.dwUrlPathLength = static_cast<DWORD>(std::size(path));
    if (!WinHttpCrackUrl(wfull.c_str(), 0, 0, &uc)) {
        throw std::runtime_error("invalid API base URL");
    }
    ParsedUrl out;
    out.host = host;
    out.port = uc.nPort;
    out.secure = (uc.nScheme == INTERNET_SCHEME_HTTPS);
    out.path = path[0] ? path : L"/";
    return out;
}

double NumOr(const json& j, const char* key) {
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

bool IsNullOrMissing(const json& parent, const char* key) {
    auto it = parent.find(key);
    return it == parent.end() || it->is_null();
}

// Latest history row timestamp, "YYYY-MM-DDTHH:MM:SS" UTC.
std::string LatestHistoryTime(const json& root) {
    if (!root.contains("history") || !root["history"].is_array() ||
        root["history"].empty()) {
        return {};
    }
    const auto& last = root["history"].back();
    if (last.contains("time") && last["time"].is_string()) {
        return last["time"].get<std::string>();
    }
    return {};
}

void MergeGold(const json& root, MarketSnapshot& snap) {
    if (IsNullOrMissing(root, "current") || root["current"].is_null()) {
        return;
    }
    const auto& cur = root["current"];
    // Keep last-good values when a field comes back empty/zero.
    if (double v = NumOr(cur, "gold18"); v > 0.0) snap.gold.gold18 = v;
    if (double v = NumOr(cur, "mesghal"); v > 0.0) snap.gold.mesghal = v;
    if (double v = NumOr(cur, "ounce"); v > 0.0) snap.gold.ounce = v;
    snap.gold.valid = snap.gold.gold18 > 0.0 || snap.gold.mesghal > 0.0;

    if (root.contains("changes") && root["changes"].is_object()) {
        for (auto it = root["changes"].begin(); it != root["changes"].end(); ++it) {
            const auto& c = it.value();
            Change ch;
            ch.price = NumOr(c, "price");
            ch.percent = NumOr(c, "percent");
            ch.available = c.value("available", true);
            snap.goldChanges[it.key()] = ch;
        }
    }
    if (root.contains("ohlc") && root["ohlc"].is_object()) {
        if (root["ohlc"].contains("gold18")) {
            const auto& o = root["ohlc"]["gold18"];
            snap.gold18Ohlc = {NumOr(o, "open"), NumOr(o, "high"), NumOr(o, "low"),
                               NumOr(o, "close"), NumOr(o, "changeAmount"),
                               NumOr(o, "changePercent"), true};
        }
        if (root["ohlc"].contains("mesghal")) {
            const auto& o = root["ohlc"]["mesghal"];
            snap.mesghalOhlc = {NumOr(o, "open"), NumOr(o, "high"), NumOr(o, "low"),
                                NumOr(o, "close"), NumOr(o, "changeAmount"),
                                NumOr(o, "changePercent"), true};
        }
    }
    std::string t = LatestHistoryTime(root);
    if (!t.empty()) {
        snap.latestDataTime = t;
    }
}

void MergeCoin(const json& root, MarketSnapshot& snap) {
    if (IsNullOrMissing(root, "current") || root["current"].is_null()) {
        return;
    }
    const auto& cur = root["current"];
    if (double v = NumOr(cur, "coin"); v > 0.0) snap.coin.coin = v;
    if (double v = NumOr(cur, "coinNim"); v > 0.0) snap.coin.coinNim = v;
    if (double v = NumOr(cur, "coinRob"); v > 0.0) snap.coin.coinRob = v;
    if (double v = NumOr(cur, "coinGhadim"); v > 0.0) snap.coin.coinGhadim = v;
    if (double v = NumOr(cur, "coinParsian"); v > 0.0) snap.coin.coinParsian = v;
    if (double v = NumOr(cur, "coinArzesh"); v > 0.0) snap.coin.coinArzesh = v;
    if (double v = NumOr(cur, "coinHobab"); v > 0.0) snap.coin.coinHobab = v;
    snap.coin.valid = snap.coin.coin > 0.0;

    if (root.contains("ohlc") && root["ohlc"].is_object() &&
        root["ohlc"].contains("coin")) {
        const auto& o = root["ohlc"]["coin"];
        snap.coinOhlc = {NumOr(o, "open"), NumOr(o, "high"), NumOr(o, "low"),
                         NumOr(o, "close"), NumOr(o, "changeAmount"),
                         NumOr(o, "changePercent"), true};
    }
    std::string t = LatestHistoryTime(root);
    if (!t.empty() && t > snap.latestDataTime) {
        snap.latestDataTime = t;
    }
}

void MergeDollar(const json& root, MarketSnapshot& snap) {
    if (IsNullOrMissing(root, "current") || root["current"].is_null()) {
        return;
    }
    const auto& cur = root["current"];
    if (double v = NumOr(cur, "price"); v > 0.0) snap.dollar.price = v;
    if (double v = NumOr(cur, "high"); v > 0.0) snap.dollar.high = v;
    if (double v = NumOr(cur, "low"); v > 0.0) snap.dollar.low = v;
    snap.dollar.valid = snap.dollar.price > 0.0;

    // /api/dollar returns ohlc at the top level (not nested under "dollar").
    if (root.contains("ohlc") && root["ohlc"].is_object()) {
        const auto& o = root["ohlc"];
        snap.dollarOhlc = {NumOr(o, "open"), NumOr(o, "high"), NumOr(o, "low"),
                           NumOr(o, "close"), NumOr(o, "changeAmount"),
                           NumOr(o, "changePercent"), true};
    }
    std::string t = LatestHistoryTime(root);
    if (!t.empty() && t > snap.latestDataTime) {
        snap.latestDataTime = t;
    }
}

std::string UtcNowIso() {
    SYSTEMTIME st{};
    GetSystemTime(&st);  // UTC
    char buf[32];
    snprintf(buf, sizeof(buf), "%04d-%02d-%02dT%02d:%02d:%02d", st.wYear, st.wMonth,
             st.wDay, st.wHour, st.wMinute, st.wSecond);
    return buf;
}

}  // namespace

GoldBotApi::GoldBotApi(std::string baseUrl) : base_(std::move(baseUrl)) {}

std::string GoldBotApi::HttpGetJson(const std::string& pathAndQuery) {
    ParsedUrl url = CrackBaseUrl(base_, pathAndQuery);

    HINTERNET session = WinHttpOpen(L"JARVISGold/1.0",
                                    WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                    WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session) {
        throw std::runtime_error("WinHttpOpen failed");
    }
    // resolve/connect 5s, send 10s, receive 15s
    WinHttpSetTimeouts(session, 5000, 5000, 10000, 15000);

    HINTERNET connect = WinHttpConnect(session, url.host.c_str(), url.port, 0);
    if (!connect) {
        WinHttpCloseHandle(session);
        throw std::runtime_error("WinHttpConnect failed");
    }

    DWORD flags = url.secure ? WINHTTP_FLAG_SECURE : 0;
    HINTERNET request = WinHttpOpenRequest(connect, L"GET", url.path.c_str(), nullptr,
                                           WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                           flags);
    if (!request) {
        WinHttpCloseHandle(connect);
        WinHttpCloseHandle(session);
        throw std::runtime_error("WinHttpOpenRequest failed");
    }

    std::string body;
    std::string error;
    do {
        if (!WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                                WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
            !WinHttpReceiveResponse(request, nullptr)) {
            error = "request failed (error " +
                    std::to_string(GetLastError()) + ")";
            break;
        }
        DWORD status = 0;
        DWORD size = sizeof(status);
        WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                            WINHTTP_HEADER_NAME_BY_INDEX, &status, &size,
                            WINHTTP_NO_HEADER_INDEX);
        if (status < 200 || status >= 300) {
            error = "HTTP " + std::to_string(status);
            break;
        }
        for (;;) {
            DWORD available = 0;
            if (!WinHttpQueryDataAvailable(request, &available)) {
                error = "read failed";
                break;
            }
            if (available == 0) {
                break;
            }
            std::vector<char> chunk(available);
            DWORD read = 0;
            if (!WinHttpReadData(request, chunk.data(), available, &read)) {
                error = "read failed";
                break;
            }
            body.append(chunk.data(), read);
        }
    } while (false);

    WinHttpCloseHandle(request);
    WinHttpCloseHandle(connect);
    WinHttpCloseHandle(session);

    if (!error.empty()) {
        throw std::runtime_error(error);
    }
    return body;
}

ApiResult GoldBotApi::FetchAll(const MarketSnapshot* base) {
    ApiResult result;
    MarketSnapshot snap;
    if (base != nullptr) {
        snap = *base;  // keep last-good values for endpoints that fail now
        snap.endpointErrors.clear();
    }
    int succeeded = 0;

    struct Endpoint {
        const char* path;
        const char* name;
        void (*merge)(const json&, MarketSnapshot&);
    };
    static const Endpoint endpoints[] = {
        {"/api/gold?range=24h", "gold", &MergeGold},
        {"/api/coin?range=24h", "coin", &MergeCoin},
        {"/api/dollar?range=24h", "dollar", &MergeDollar},
    };

    for (const auto& ep : endpoints) {
        try {
            std::string body = HttpGetJson(ep.path);
            json root = json::parse(body);
            ep.merge(root, snap);
            ++succeeded;
        } catch (const std::exception& e) {
            snap.endpointErrors.push_back(std::string(ep.name) + ": " + e.what());
        } catch (...) {
            snap.endpointErrors.push_back(std::string(ep.name) + ": unknown error");
        }
    }

    snap.fetchedAtUtc = UtcNowIso();
    snap.hasAnyData = snap.gold.valid || snap.coin.valid || snap.dollar.valid;
    result.snapshot = std::move(snap);
    result.ok = succeeded > 0;
    if (!result.ok) {
        result.error = result.snapshot.endpointErrors.empty()
                           ? "no data"
                           : result.snapshot.endpointErrors.front();
    }
    return result;
}

}  // namespace jarvis
