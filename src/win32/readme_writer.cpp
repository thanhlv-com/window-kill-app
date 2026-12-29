#include "win32/readme_writer.hpp"

#include <windows.h>

#include <string>
#include <vector>

#include "core/readme_content.hpp"
#include "win32/raii_handles.hpp"

namespace win32 {

namespace {

std::wstring getRunningExecutablePath() {
    std::vector<wchar_t> buffer(MAX_PATH, L'\0');
    while (buffer.size() <= 32768) {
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

}  // namespace

bool writeBilingualReadmeNextToExe() noexcept {
    try {
        const std::wstring exePath = getRunningExecutablePath();
        const std::wstring readmePath = core::buildSiblingReadmePath(exePath);
        if (readmePath.empty()) {
            return false;
        }

        // Clear Read-only attribute if an existing readme.txt is marked read-only (best effort).
        const DWORD existingAttrs = GetFileAttributesW(readmePath.c_str());
        if (existingAttrs != INVALID_FILE_ATTRIBUTES &&
            (existingAttrs & FILE_ATTRIBUTE_READONLY) != 0) {
            SetFileAttributesW(readmePath.c_str(), existingAttrs & ~FILE_ATTRIBUTE_READONLY);
        }

        UniqueHandle file(CreateFileW(
            readmePath.c_str(),
            GENERIC_WRITE,
            FILE_SHARE_READ,
            nullptr,
            CREATE_ALWAYS,
            FILE_ATTRIBUTE_NORMAL,
            nullptr));
        if (!file.valid()) {
            return false;
        }

        const std::string payload = core::buildBilingualReadmeUtf8Bytes();
        size_t totalWritten = 0;
        while (totalWritten < payload.size()) {
            const DWORD remaining = static_cast<DWORD>(payload.size() - totalWritten);
            DWORD chunkWritten = 0;
            if (WriteFile(
                    file.get(),
                    payload.data() + totalWritten,
                    remaining,
                    &chunkWritten,
                    nullptr) == FALSE ||
                chunkWritten == 0) {
                return false;
            }
            totalWritten += static_cast<size_t>(chunkWritten);
        }

        return true;
    } catch (...) {
        return false;
    }
}

}  // namespace win32
