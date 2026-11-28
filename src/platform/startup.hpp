#pragma once

#include <windows.h>

#include <string>

namespace jarvis {

// "Run at Windows startup" support via the per-user Run registry key.
// No admin rights are required (HKCU only).
namespace Startup {

constexpr const wchar_t* kRunValueName = L"JARVISGold";

bool IsEnabled();
bool SetEnabled(bool enable, const std::wstring& exePath);

}  // namespace Startup

}  // namespace jarvis
