#pragma once

#include <string>
#include <string_view>

namespace win32 {

// Resolves the current process token's Known Desktop directory (including OneDrive redirection).
std::wstring resolveCurrentUserDesktopDirectory();

// Resolves the interactive user's <Desktop>\image path while isolating Over-the-Shoulder UAC.
std::wstring resolveDesktopImageDirectory(std::wstring_view forwardedDesktopDir);

}  // namespace win32
