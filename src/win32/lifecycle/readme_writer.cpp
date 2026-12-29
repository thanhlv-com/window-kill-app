#include "win32/lifecycle/readme_writer.hpp"

#include <windows.h>

#include <cstddef>
#include <string>

#include "core/readme_content.hpp"
#include "win32/system/executable_path.hpp"
#include "win32/system/raii_handles.hpp"

namespace win32 {

namespace {

void clearReadOnlyAttributeIfPresent(const std::wstring& filePath) noexcept {
    const DWORD existingAttributes = GetFileAttributesW(filePath.c_str());
    if (existingAttributes == INVALID_FILE_ATTRIBUTES) {
        return;
    }

    if ((existingAttributes & FILE_ATTRIBUTE_READONLY) != 0) {
        SetFileAttributesW(filePath.c_str(), existingAttributes & ~FILE_ATTRIBUTE_READONLY);
    }
}

bool writeAllBytes(HANDLE fileHandle, const std::string& payload) noexcept {
    size_t totalWritten = 0;

    while (totalWritten < payload.size()) {
        const DWORD remainingBytes = static_cast<DWORD>(payload.size() - totalWritten);
        DWORD chunkWritten = 0;
        const BOOL writeOk = WriteFile(
            fileHandle,
            payload.data() + totalWritten,
            remainingBytes,
            &chunkWritten,
            nullptr);
        if (writeOk == FALSE || chunkWritten == 0) {
            return false;
        }

        totalWritten += static_cast<size_t>(chunkWritten);
    }

    return true;
}

}  // namespace

bool writeBilingualReadmeNextToExe() noexcept {
    try {
        const std::wstring executablePath = getCurrentExecutablePath();
        const std::wstring readmePath = core::buildSiblingReadmePath(executablePath);
        if (readmePath.empty()) {
            return false;
        }

        clearReadOnlyAttributeIfPresent(readmePath);

        UniqueHandle fileHandle(CreateFileW(
            readmePath.c_str(),
            GENERIC_WRITE,
            FILE_SHARE_READ,
            nullptr,
            CREATE_ALWAYS,
            FILE_ATTRIBUTE_NORMAL,
            nullptr));
        if (!fileHandle.valid()) {
            return false;
        }

        const std::string payload = core::buildBilingualReadmeUtf8Bytes();
        return writeAllBytes(fileHandle.get(), payload);
    } catch (...) {
        // Constitution III: Read-only directories or I/O failures must never block stealth startup.
        return false;
    }
}

}  // namespace win32
