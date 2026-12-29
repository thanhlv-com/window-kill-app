#include "test_runner.hpp"

#include "core/capture_destination.hpp"

using core::CaptureDestinationContext;
using core::appendImageSubdirectory;
using core::quoteWin32CommandLineArg;
using core::resolveCaptureImageDirectory;

TEST_CASE(CaptureDestination_UsesForwardedDesktopDirWithHighestPriority) {
    CaptureDestinationContext ctx{};
    ctx.forwardedDesktopDir = L"C:\\Users\\Student\\OneDrive\\Desktop";
    ctx.shellUserDesktopDir = L"C:\\Users\\Other\\Desktop";
    ctx.currentProcessDesktopDir = L"C:\\Users\\Admin\\Desktop";
    ctx.isCrossAccountElevation = true;

    EXPECT_EQ(
        resolveCaptureImageDirectory(ctx),
        std::wstring(L"C:\\Users\\Student\\OneDrive\\Desktop\\image"));
}

TEST_CASE(CaptureDestination_UsesShellUserDesktopUnderDirectOtsElevation) {
    CaptureDestinationContext ctx{};
    ctx.shellUserDesktopDir = L"C:\\Users\\StandardUser\\Desktop\\";
    ctx.currentProcessDesktopDir = L"C:\\Users\\Admin\\Desktop";
    ctx.isCrossAccountElevation = true;

    EXPECT_EQ(
        resolveCaptureImageDirectory(ctx),
        std::wstring(L"C:\\Users\\StandardUser\\Desktop\\image"));
}

TEST_CASE(CaptureDestination_NeverFallsBackToAdminDesktopWhenOtsResolutionFails) {
    CaptureDestinationContext ctx{};
    ctx.currentProcessDesktopDir = L"C:\\Users\\Admin\\Desktop";
    ctx.isCrossAccountElevation = true;

    EXPECT_EQ(resolveCaptureImageDirectory(ctx), std::wstring{});
}

TEST_CASE(CaptureDestination_UsesCurrentProcessDesktopForSameUserOrStandardMode) {
    CaptureDestinationContext ctx{};
    ctx.currentProcessDesktopDir = L"C:\\Users\\Alice\\Desktop";
    ctx.isCrossAccountElevation = false;

    EXPECT_EQ(
        resolveCaptureImageDirectory(ctx),
        std::wstring(L"C:\\Users\\Alice\\Desktop\\image"));
}

TEST_CASE(CaptureDestination_ReturnsEmptyWhenAllDesktopSourcesMissing) {
    CaptureDestinationContext ctx{};
    EXPECT_EQ(resolveCaptureImageDirectory(ctx), std::wstring{});
    EXPECT_EQ(appendImageSubdirectory(L""), std::wstring{});
}

TEST_CASE(CaptureDestination_QuotesWin32CommandLinePathsSafely) {
    EXPECT_EQ(
        quoteWin32CommandLineArg(L"C:\\Users\\Van Thanh\\OneDrive - Org\\Desktop"),
        std::wstring(L"\"C:\\Users\\Van Thanh\\OneDrive - Org\\Desktop\""));

    // Trailing backslash must be doubled so closing quote is not escaped
    EXPECT_EQ(
        quoteWin32CommandLineArg(L"C:\\Users\\Alice\\Desktop\\"),
        std::wstring(L"\"C:\\Users\\Alice\\Desktop\\\\\""));

    // Embedded quotes and preceding backslashes must be escaped per CommandLineToArgvW rules
    EXPECT_EQ(
        quoteWin32CommandLineArg(L"C:\\Path\\\"Quoted\""),
        std::wstring(L"\"C:\\Path\\\\\\\"Quoted\\\"\""));
}
