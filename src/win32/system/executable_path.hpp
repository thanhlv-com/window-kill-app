#pragma once

#include <string>

namespace win32 {

// Returns the full path of the currently executing binary, or empty on failure.
std::wstring getCurrentExecutablePath();

}  // namespace win32
