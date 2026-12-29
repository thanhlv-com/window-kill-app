#pragma once

#include <string>
#include <string_view>

namespace win32 {

// Resolves the current process token's Known Desktop directory (including OneDrive redirection).
std::wstring resolveCurrentUserDesktopDirectory();

// Captures the full virtual desktop (all monitors) and saves a unique PNG
// inside the interactive user's <Desktop>\image\. Fails silently with zero UI.
bool captureScreenshotToDesktopImage(std::wstring_view forwardedDesktopDir = {}) noexcept;

}  // namespace win32
