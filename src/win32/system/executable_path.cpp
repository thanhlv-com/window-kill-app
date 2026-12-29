#include "win32/system/executable_path.hpp"

#include <windows.h>

#include <cstddef>
#include <vector>

namespace win32 {

namespace {

constexpr size_t kMaxExtendedPathLength = 32768;

}  // namespace

std::wstring getCurrentExecutablePath() {
    std::vector<wchar_t> buffer(MAX_PATH, L'\0');

    while (buffer.size() <= kMaxExtendedPathLength) {
        const DWORD copied = GetModuleFileNameW(
            nullptr,
            buffer.data(),
            static_cast<DWORD>(buffer.size()));
        if (copied == 0) {
            return {};
        }

        if (copied < buffer.size() - 1) {
            return std::wstring(buffer.data(), copied);
        }

        buffer.resize(buffer.size() * 2, L'\0');
    }

    return {};
}

}  // namespace win32
