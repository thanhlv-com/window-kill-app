#pragma once

namespace win32 {

// Captures the full virtual desktop (all monitors) and saves a unique PNG
// inside <User Desktop>\image\. Fails silently (returns false) with zero UI.
bool captureScreenshotToDesktopImage() noexcept;

}  // namespace win32
