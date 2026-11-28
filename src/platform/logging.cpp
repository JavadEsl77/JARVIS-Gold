#include "logging.hpp"

#include <cstdarg>
#include <filesystem>

namespace jarvis {

std::mutex Logger::mutex_;
FILE* Logger::file_ = nullptr;
bool Logger::initialized_ = false;

namespace {

std::filesystem::path LogDirectory() {
    wchar_t appData[MAX_PATH]{};
    if (GetEnvironmentVariableW(L"APPDATA", appData, MAX_PATH) == 0) {
        return {};
    }
    return std::filesystem::path(appData) / L"JARVISGold";
}

std::wstring FormatMessage(const wchar_t* fmt, va_list args) {
    wchar_t buf[1024];
    _vsnwprintf_s(buf, _countof(buf), _TRUNCATE, fmt, args);
    return buf;
}

}  // namespace

void Logger::Initialize() {
    std::lock_guard lock(mutex_);
    if (initialized_) {
        return;
    }
    initialized_ = true;
    std::error_code ec;
    auto dir = LogDirectory();
    if (dir.empty()) {
        return;
    }
    std::filesystem::create_directories(dir, ec);
    auto path = dir / L"jarvis.log";
    _wfopen_s(&file_, path.c_str(), L"a, ccs=UTF-8");
}

void Logger::Shutdown() {
    std::lock_guard lock(mutex_);
    if (file_) {
        fclose(file_);
        file_ = nullptr;
    }
}

void Logger::Write(const wchar_t* level, const wchar_t* message) {
    SYSTEMTIME st{};
    GetLocalTime(&st);
    wchar_t line[1280];
    _snwprintf_s(line, _countof(line), _TRUNCATE, L"[%04d-%02d-%02d %02d:%02d:%02d] [%s] %s\n",
                 st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, level,
                 message);
    OutputDebugStringW(line);
    std::lock_guard lock(mutex_);
    if (file_) {
        // Convert to UTF-8 so the file stays readable regardless of locale.
        int len = WideCharToMultiByte(CP_UTF8, 0, line, -1, nullptr, 0, nullptr, nullptr);
        if (len > 0) {
            std::string utf8(static_cast<size_t>(len), '\0');
            WideCharToMultiByte(CP_UTF8, 0, line, -1, utf8.data(), len, nullptr, nullptr);
            fputs(utf8.c_str(), file_);
            fflush(file_);
        }
    }
}

void Logger::Info(const wchar_t* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    Write(L"INFO", FormatMessage(fmt, args).c_str());
    va_end(args);
}

void Logger::Warn(const wchar_t* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    Write(L"WARN", FormatMessage(fmt, args).c_str());
    va_end(args);
}

void Logger::Error(const wchar_t* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    Write(L"ERROR", FormatMessage(fmt, args).c_str());
    va_end(args);
}

}  // namespace jarvis
