#include "test_runner.hpp"

#include <unordered_set>

#include "core/screenshot_naming.hpp"

using core::LocalTimestamp;
using core::buildUniqueScreenshotFilename;
using core::formatScreenshotBaseName;

TEST_CASE(ScreenshotNaming_FormatsZeroPaddedTimestamp) {
    LocalTimestamp ts{2026, 3, 5, 8, 4, 9, 7};
    EXPECT_EQ(formatScreenshotBaseName(ts), std::wstring(L"screenshot_20260305_080409_007"));
}

TEST_CASE(ScreenshotNaming_UsesPrimaryNameWhenFree) {
    LocalTimestamp ts{2026, 12, 14, 20, 15, 30, 123};
    const std::wstring name = buildUniqueScreenshotFilename(
        ts,
        [](const std::wstring&) { return false; });
    EXPECT_EQ(name, std::wstring(L"screenshot_20261214_201530_123.png"));
}

TEST_CASE(ScreenshotNaming_AvoidsCollisionsWithinSameMillisecond) {
    LocalTimestamp ts{2026, 12, 14, 20, 15, 30, 500};
    std::unordered_set<std::wstring> existing;

    auto exists = [&existing](const std::wstring& name) {
        return existing.find(name) != existing.end();
    };

    const std::wstring first = buildUniqueScreenshotFilename(ts, exists);
    existing.insert(first);
    const std::wstring second = buildUniqueScreenshotFilename(ts, exists);
    existing.insert(second);
    const std::wstring third = buildUniqueScreenshotFilename(ts, exists);
    existing.insert(third);

    EXPECT_EQ(first, std::wstring(L"screenshot_20261214_201530_500.png"));
    EXPECT_EQ(second, std::wstring(L"screenshot_20261214_201530_500_01.png"));
    EXPECT_EQ(third, std::wstring(L"screenshot_20261214_201530_500_02.png"));
    EXPECT_EQ(existing.size(), static_cast<size_t>(3));
}

TEST_CASE(ScreenshotNaming_ReturnsEmptyWhenAttemptsExhausted) {
    LocalTimestamp ts{2026, 12, 14, 20, 15, 30, 999};
    const std::wstring name = buildUniqueScreenshotFilename(
        ts,
        [](const std::wstring&) { return true; },
        3);
    EXPECT_TRUE(name.empty());
}
