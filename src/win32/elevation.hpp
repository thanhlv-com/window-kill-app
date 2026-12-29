#pragma once

#include <string>
#include <string_view>

namespace win32 {

constexpr wchar_t kNoElevateArg[] = L"--no-elevate";
constexpr wchar_t kDesktopDirArg[] = L"--desktop-dir";

bool isProcessElevated() noexcept;
bool hasNoElevateArg() noexcept;
std::wstring getDesktopDirArg();
bool requestSelfElevation(std::wstring_view desktopDir = {}) noexcept;
bool enableDebugPrivilege() noexcept;

}  // namespace win32
