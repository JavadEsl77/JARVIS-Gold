#pragma once

#include <string>

namespace jarvis {

// Persisted user settings. Stored as INI under
// %APPDATA%\JARVISGold\settings.ini so nothing machine-specific is baked
// into the executable.
struct AppConfig {
    std::wstring apiBase = L"https://telegram-ai-bot.javades755.workers.dev";
    int refreshSeconds = 300;       // market poll interval
    std::wstring theme = L"gold";   // gold, emerald or blue
    bool showGold18 = true;
    bool showMesghal = true;
    bool showOunce = true;
    bool showCoins = true;
    bool showDollar = true;
    bool showCoinNim = true;
    bool showCoinRob = true;
    bool showCoinGhadim = true;
    bool showCoinParsian = true;
    bool showCoinArzesh = true;
    bool showCoinHobab = true;
    int x = 0;
    int y = 0;
    int width = 0;                  // 0 = use default content size
    int height = 0;
    bool hasPosition = false;       // true once the user moved/resized
    bool startWithWindows = false;  // mirrors the Run registry key
};

class Config {
public:
    // Loads settings from `path`; missing file/keys keep the defaults.
    bool Load(const std::wstring& path);
    bool Save(const std::wstring& path) const;

    AppConfig values;
};

// Returns %APPDATA%\JARVISGold (creating it if needed) or empty on failure.
std::wstring AppDataDir();
std::wstring SettingsPath();
std::wstring CachePath();

}  // namespace jarvis
