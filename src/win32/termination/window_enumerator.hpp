#pragma once

#include <windows.h>
#include <shobjidl.h>

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include "core/process_selector.hpp"

namespace win32 {

// Reads the Win32 window class name, returning an empty string on failure.
std::wstring queryWindowClassName(HWND windowHandle);

// Enumerates top-level desktop windows (including cross-Virtual-Desktop and UWP children).
std::vector<core::WindowDescriptor> collectTopLevelWindows(
    const std::unordered_map<uint32_t, std::wstring>& imageByPid,
    IVirtualDesktopManager* virtualDesktopManager,
    bool includeHiddenWindows);

}  // namespace win32
