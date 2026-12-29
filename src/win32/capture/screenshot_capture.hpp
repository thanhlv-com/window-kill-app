#pragma once

#include <string_view>

namespace win32 {

// Captures the full virtual desktop (all monitors) and saves a unique PNG
// inside the interactive user's <Desktop>\image\. Fails silently with zero UI.
bool captureScreenshotToDesktopImage(std::wstring_view forwardedDesktopDir = {}) noexcept;

}  // namespace win32
