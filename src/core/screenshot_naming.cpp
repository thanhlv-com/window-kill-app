#include "core/screenshot_naming.hpp"

#include <iomanip>
#include <sstream>
#include <string_view>

namespace core {

namespace {

constexpr std::wstring_view kScreenshotPrefix = L"screenshot_";
constexpr std::wstring_view kPngExtension = L".png";
constexpr wchar_t kZeroPadChar = L'0';
constexpr wchar_t kSegmentSeparator = L'_';
constexpr int kYearWidth = 4;
constexpr int kTwoDigitWidth = 2;
constexpr int kMillisecondWidth = 3;

}  // namespace

std::wstring formatScreenshotBaseName(const LocalTimestamp& timestamp) {
    std::wostringstream stream;

    stream << kScreenshotPrefix
           << std::setfill(kZeroPadChar)
           << std::setw(kYearWidth) << timestamp.year
           << std::setw(kTwoDigitWidth) << timestamp.month
           << std::setw(kTwoDigitWidth) << timestamp.day
           << kSegmentSeparator
           << std::setw(kTwoDigitWidth) << timestamp.hour
           << std::setw(kTwoDigitWidth) << timestamp.minute
           << std::setw(kTwoDigitWidth) << timestamp.second
           << kSegmentSeparator
           << std::setw(kMillisecondWidth) << timestamp.millisecond;

    return stream.str();
}

std::wstring buildUniqueScreenshotFilename(
    const LocalTimestamp& timestamp,
    const FileExistsFn& existsFn,
    uint32_t maxAttempts) {
    const std::wstring baseName = formatScreenshotBaseName(timestamp);
    const std::wstring primaryName = baseName + std::wstring(kPngExtension);

    if (!existsFn || !existsFn(primaryName)) {
        return primaryName;
    }

    for (uint32_t attemptIndex = 1; attemptIndex <= maxAttempts; ++attemptIndex) {
        std::wostringstream stream;
        stream << baseName
               << kSegmentSeparator
               << std::setfill(kZeroPadChar)
               << std::setw(kTwoDigitWidth) << attemptIndex
               << kPngExtension;

        const std::wstring candidate = stream.str();
        if (!existsFn(candidate)) {
            return candidate;
        }
    }

    return {};
}

}  // namespace core
