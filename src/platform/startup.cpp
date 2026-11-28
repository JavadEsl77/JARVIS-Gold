#include "startup.hpp"

namespace jarvis {
namespace Startup {
namespace {

constexpr const wchar_t* kRunKey =
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";

}  // namespace

bool IsEnabled() {
    wchar_t buf[1024]{};
    DWORD size = sizeof(buf);
    LONG rc = RegGetValueW(HKEY_CURRENT_USER, kRunKey, kRunValueName, RRF_RT_REG_SZ,
                           nullptr, buf, &size);
    return rc == ERROR_SUCCESS && buf[0] != L'\0';
}

bool SetEnabled(bool enable, const std::wstring& exePath) {
    if (!enable) {
        return RegDeleteKeyValueW(HKEY_CURRENT_USER, kRunKey, kRunValueName) == ERROR_SUCCESS ||
               GetLastError() == ERROR_FILE_NOT_FOUND;
    }
    if (exePath.empty()) {
        return false;
    }
    // Quote the path so spaces survive the Run key parsing.
    std::wstring quoted = L"\"" + exePath + L"\"";
    return RegSetKeyValueW(HKEY_CURRENT_USER, kRunKey, kRunValueName, RRF_RT_REG_SZ,
                           quoted.c_str(),
                           static_cast<DWORD>((quoted.size() + 1) * sizeof(wchar_t))) ==
           ERROR_SUCCESS;
}

}  // namespace Startup
}  // namespace jarvis
