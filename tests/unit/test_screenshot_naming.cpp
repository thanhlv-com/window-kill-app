#include "test_runner.hpp"

#include <unordered_set>

#include "core/screenshot_naming.hpp"

using core::LocalTimestamp;
using core::buildUniqueScreenshotFilename;
using core::formatScreenshotBaseName;

TEST_CASE(ScreenshotNaming_FormatsZeroPaddedTimestamp) {
    const LocalTimestamp timestamp{2026, 3, 5, 8, 4, 9, 7};
    EXPECT_EQ(
        formatScreenshotBaseName(timestamp),
        std::wstring(L"screenshot_20260305_080409_007"));
}

TEST_CASE(ScreenshotNaming_UsesPrimaryNameWhenFree) {
    const LocalTimestamp timestamp{2026, 12, 14, 20, 15, 30, 123};
    const std::wstring filename = buildUniqueScreenshotFilename(
        timestamp,
        [](const std::wstring&) {
            return false;
        });

    EXPECT_EQ(filename, std::wstring(L"screenshot_20261214_201530_123.png"));
}

TEST_CASE(ScreenshotNaming_AvoidsCollisionsWithinSameMillisecond) {
    const LocalTimestamp timestamp{2026, 12, 14, 20, 15, 30, 500};
    std::unordered_set<std::wstring> existingFiles;

    auto fileExists = [&existingFiles](const std::wstring& filename) {
        return existingFiles.find(filename) != existingFiles.end();
    };

    const std::wstring first = buildUniqueScreenshotFilename(timestamp, fileExists);
    existingFiles.insert(first);

    const std::wstring second = buildUniqueScreenshotFilename(timestamp, fileExists);
    existingFiles.insert(second);

    const std::wstring third = buildUniqueScreenshotFilename(timestamp, fileExists);
    existingFiles.insert(third);

    EXPECT_EQ(first, std::wstring(L"screenshot_20261214_201530_500.png"));
    EXPECT_EQ(second, std::wstring(L"screenshot_20261214_201530_500_01.png"));
    EXPECT_EQ(third, std::wstring(L"screenshot_20261214_201530_500_02.png"));
    EXPECT_EQ(existingFiles.size(), static_cast<size_t>(3));
}

TEST_CASE(ScreenshotNaming_ReturnsEmptyWhenAttemptsExhausted) {
    const LocalTimestamp timestamp{2026, 12, 14, 20, 15, 30, 999};
    const std::wstring filename = buildUniqueScreenshotFilename(
        timestamp,
        [](const std::wstring&) {
            return true;
        },
        3);

    EXPECT_TRUE(filename.empty());
}
