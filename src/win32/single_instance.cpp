#include "win32/single_instance.hpp"

#include <windows.h>

#include <utility>

namespace win32 {

bool SingleInstance::isAlreadyRunning() noexcept {
    HANDLE existing = OpenMutexW(SYNCHRONIZE, FALSE, kMutexName);
    if (existing != nullptr) {
        CloseHandle(existing);
        return true;
    }

    // Elevated (High Integrity) owner denies SYNCHRONIZE to Medium Integrity callers.
    return GetLastError() == ERROR_ACCESS_DENIED;
}

bool SingleInstance::tryAcquire() noexcept {
    UniqueHandle handle(CreateMutexW(nullptr, TRUE, kMutexName));
    if (!handle.valid()) {
        return false;
    }

    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        return false;
    }

    mutex_ = std::move(handle);
    return true;
}

}  // namespace win32
