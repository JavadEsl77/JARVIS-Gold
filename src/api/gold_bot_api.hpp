#pragma once

#include <string>

#include "../models/market_data.hpp"

namespace jarvis {

// Outcome of one fetch cycle. `ok` means at least one endpoint returned
// usable data; per-endpoint failures are listed in snapshot.endpointErrors.
struct ApiResult {
    bool ok = false;
    std::string error;  // top-level failure description when !ok
    MarketSnapshot snapshot;
};

// Synchronous client for the Gold Bot REST API (Cloudflare Worker).
// All methods are safe to call from a worker thread; nothing here touches
// the UI. The app layer owns threading, scheduling and retries.
class GoldBotApi {
public:
    // baseUrl example: "https://telegram-ai-bot.javades755.workers.dev"
    // (scheme optional, defaults to https; may include a port).
    explicit GoldBotApi(std::string baseUrl);

    // Fetches /api/gold, /api/coin and /api/dollar (range=24h) and merges
    // them into one MarketSnapshot. When `base` is provided its values are
    // used as the starting point so endpoints that fail keep their last
    // successful values (per-endpoint cache). Throws nothing; failures are
    // reported through ApiResult.
    ApiResult FetchAll(const MarketSnapshot* base = nullptr);

    // Single-endpoint GET used by FetchAll; exposed for tests.
    std::string HttpGetJson(const std::string& pathAndQuery);

private:
    std::string base_;
};

}  // namespace jarvis
