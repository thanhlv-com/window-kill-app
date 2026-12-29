#pragma once

#include <cstdint>
#include <functional>
#include <string>

namespace core {

struct LocalTimestamp {
    uint16_t year = 0;
    uint16_t month = 0;
    uint16_t day = 0;
    uint16_t hour = 0;
    uint16_t minute = 0;
    uint16_t second = 0;
    uint16_t millisecond = 0;
};

using FileExistsFn = std::function<bool(const std::wstring&)>;

std::wstring formatScreenshotBaseName(const LocalTimestamp& ts);

std::wstring buildUniqueScreenshotFilename(
    const LocalTimestamp& ts,
    const FileExistsFn& existsFn,
    uint32_t maxAttempts = 1000);

}  // namespace core
