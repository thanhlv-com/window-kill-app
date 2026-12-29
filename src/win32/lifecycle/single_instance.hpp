#pragma once

#include "win32/system/raii_handles.hpp"

namespace win32 {

class SingleInstance {
public:
    SingleInstance() noexcept = default;
    ~SingleInstance() noexcept = default;

    SingleInstance(const SingleInstance&) = delete;
    SingleInstance& operator=(const SingleInstance&) = delete;

    static bool isAlreadyRunning() noexcept;
    bool tryAcquire() noexcept;

private:
    static constexpr wchar_t kMutexName[] = L"Local\\WindowKillApp_SingleInstance_v1";
    UniqueHandle mutex_;
};

}  // namespace win32
