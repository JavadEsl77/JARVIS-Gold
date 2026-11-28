#pragma once

#include <string>

#include "market_data.hpp"

namespace jarvis {

// Serializes a MarketSnapshot to/from JSON for the on-disk cache so the
// widget can show last-known prices after a restart or while offline.
// These are plain JSON helpers; no API contract is implied.
std::string SnapshotToJson(const MarketSnapshot& snapshot);
bool SnapshotFromJson(const std::string& text, MarketSnapshot& out);

// Converts an API history timestamp ("YYYY-MM-DDTHH:MM:SS", UTC) to a
// local-time "HH:MM" string for display. Returns the input unchanged on
// parse failure.
std::string FormatApiTimeLocal(const std::string& isoUtc);

}  // namespace jarvis
