#include "core/screenshot_naming.hpp"

#include <iomanip>
#include <sstream>

namespace core {

std::wstring formatScreenshotBaseName(const LocalTimestamp& ts) {
    std::wostringstream oss;
    oss << L"screenshot_"
        << std::setfill(L'0')
        << std::setw(4) << ts.year
        << std::setw(2) << ts.month
        << std::setw(2) << ts.day
        << L'_'
        << std::setw(2) << ts.hour
        << std::setw(2) << ts.minute
        << std::setw(2) << ts.second
        << L'_'
        << std::setw(3) << ts.millisecond;
    return oss.str();
}

std::wstring buildUniqueScreenshotFilename(
    const LocalTimestamp& ts,
    const FileExistsFn& existsFn,
    uint32_t maxAttempts) {
    const std::wstring base = formatScreenshotBaseName(ts);
    const std::wstring primary = base + L".png";

    if (!existsFn || !existsFn(primary)) {
        return primary;
    }

    for (uint32_t idx = 1; idx <= maxAttempts; ++idx) {
        std::wostringstream oss;
        oss << base << L'_' << std::setfill(L'0') << std::setw(2) << idx << L".png";
        const std::wstring candidate = oss.str();
        if (!existsFn(candidate)) {
            return candidate;
        }
    }

    return {};
}

}  // namespace core
