#pragma once

namespace win32 {

constexpr wchar_t kNoElevateArg[] = L"--no-elevate";

bool isProcessElevated() noexcept;
bool hasNoElevateArg() noexcept;
bool requestSelfElevation() noexcept;
bool enableDebugPrivilege() noexcept;

}  // namespace win32
