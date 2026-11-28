#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace jarvis {

// Percentage/amount change of a quote over a look-back window.
struct Change {
    double price = 0.0;
    double percent = 0.0;
    bool available = false;
};

struct Ohlc {
    double open = 0.0;
    double high = 0.0;
    double low = 0.0;
    double close = 0.0;
    double changeAmount = 0.0;
    double changePercent = 0.0;
    bool valid = false;
};

struct GoldQuote {
    double gold18 = 0.0;   // 18-karat gold, Toman per gram
    double mesghal = 0.0;  // mesghal gold, Toman
    double ounce = 0.0;    // international spot, USD per troy ounce
    bool valid = false;
};

struct CoinQuote {
    double coin = 0.0;        // Emami (full) coin
    double coinNim = 0.0;     // half coin
    double coinRob = 0.0;     // quarter coin
    double coinGhadim = 0.0;  // ancient coin
    double coinParsian = 0.0; // Parsian coin
    double coinArzesh = 0.0;  // coin by bullion value
    double coinHobab = 0.0;   // small gold coin (hobab)
    bool valid = false;
};

struct DollarQuote {
    double price = 0.0;
    double high = 0.0;
    double low = 0.0;
    bool valid = false;
};

// Aggregated market state built from the Gold Bot REST endpoints
// (/api/gold, /api/coin, /api/dollar). `latestDataTime` is the timestamp of
// the newest history row reported by the API (UTC, "YYYY-MM-DDTHH:MM:SS").
struct MarketSnapshot {
    GoldQuote gold;
    CoinQuote coin;
    DollarQuote dollar;

    // Gold changes keyed by window: "30m", "2h", "6h", "24h".
    std::map<std::string, Change> goldChanges;

    Ohlc gold18Ohlc;
    Ohlc mesghalOhlc;
    Ohlc coinOhlc;
    Ohlc dollarOhlc;

    std::string latestDataTime;  // newest history timestamp (UTC)
    std::string fetchedAtUtc;    // local time the fetch completed (UTC ISO)
    std::vector<std::string> endpointErrors;  // endpoints that failed this fetch
    bool hasAnyData = false;
};

// Human-readable connection status shown in the widget header.
enum class ConnectionState {
    Connecting,  // first fetch in flight, no data yet
    Online,      // last fetch succeeded
    Stale,       // showing cached/last-good data while fetches keep failing
    Error        // fetch failed and no usable data exists
};

}  // namespace jarvis
