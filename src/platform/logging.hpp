#pragma once

#include <windows.h>

#include <cstdio>
#include <mutex>
#include <string>

namespace jarvis {

// Minimal file+debug logger. All public functions are thread-safe.
class Logger {
public:
    // Initializes the log file under %APPDATA%\JARVISGold\jarvis.log.
    // Safe to call once at startup; falls back to debug output only.
    static void Initialize();
    static void Shutdown();

    static void Info(const wchar_t* fmt, ...);
    static void Warn(const wchar_t* fmt, ...);
    static void Error(const wchar_t* fmt, ...);

private:
    static void Write(const wchar_t* level, const wchar_t* message);

    static std::mutex mutex_;
    static HANDLE file_;
    static bool initialized_;
};

}  // namespace jarvis
