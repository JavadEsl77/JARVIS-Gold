#include "config.hpp"

#include <windows.h>

#include <filesystem>

namespace jarvis {
namespace {

constexpr const wchar_t* kSection = L"widget";

int GetInt(const std::wstring& path, const wchar_t* key, int fallback) {
    return static_cast<int>(GetPrivateProfileIntW(kSection, key, fallback, path.c_str()));
}

std::wstring GetStr(const std::wstring& path, const wchar_t* key,
                    const std::wstring& fallback) {
    wchar_t buf[1024]{};
    GetPrivateProfileStringW(kSection, key, fallback.c_str(), buf, static_cast<DWORD>(std::size(buf)),
                             path.c_str());
    return buf;
}

}  // namespace

std::wstring AppDataDir() {
    wchar_t appData[MAX_PATH]{};
    if (GetEnvironmentVariableW(L"APPDATA", appData, MAX_PATH) == 0) {
        return {};
    }
    auto dir = std::filesystem::path(appData) / L"JARVISGold";
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    return dir.wstring();
}

std::wstring SettingsPath() {
    auto dir = AppDataDir();
    return dir.empty() ? std::wstring{} : dir + L"\\settings.ini";
}

std::wstring CachePath() {
    auto dir = AppDataDir();
    return dir.empty() ? std::wstring{} : dir + L"\\cache.json";
}

bool Config::Load(const std::wstring& path) {
    if (path.empty() || GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) {
        return false;
    }
    values.apiBase = GetStr(path, L"api_base", values.apiBase);
    values.refreshSeconds = GetInt(path, L"refresh_seconds", values.refreshSeconds);
    if (values.refreshSeconds < 30) {
        values.refreshSeconds = 30;
    }
    if (values.refreshSeconds > 3600) {
        values.refreshSeconds = 3600;
    }
    values.x = GetInt(path, L"x", values.x);
    values.y = GetInt(path, L"y", values.y);
    values.width = GetInt(path, L"width", values.width);
    values.height = GetInt(path, L"height", values.height);
    values.hasPosition = GetInt(path, L"has_position", 0) != 0;
    values.startWithWindows = GetInt(path, L"start_with_windows", 0) != 0;
    return true;
}

bool Config::Save(const std::wstring& path) const {
    if (path.empty()) {
        return false;
    }
    bool ok = true;
    ok &= WritePrivateProfileStringW(kSection, L"api_base", values.apiBase.c_str(), path.c_str()) != 0;
    ok &= WritePrivateProfileStringW(kSection, L"refresh_seconds",
                                     std::to_wstring(values.refreshSeconds).c_str(), path.c_str()) != 0;
    ok &= WritePrivateProfileStringW(kSection, L"x", std::to_wstring(values.x).c_str(), path.c_str()) != 0;
    ok &= WritePrivateProfileStringW(kSection, L"y", std::to_wstring(values.y).c_str(), path.c_str()) != 0;
    ok &= WritePrivateProfileStringW(kSection, L"width", std::to_wstring(values.width).c_str(), path.c_str()) != 0;
    ok &= WritePrivateProfileStringW(kSection, L"height", std::to_wstring(values.height).c_str(), path.c_str()) != 0;
    ok &= WritePrivateProfileStringW(kSection, L"has_position", values.hasPosition ? L"1" : L"0", path.c_str()) != 0;
    ok &= WritePrivateProfileStringW(kSection, L"start_with_windows",
                                     values.startWithWindows ? L"1" : L"0", path.c_str()) != 0;
    return ok;
}

}  // namespace jarvis
