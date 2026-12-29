#include "test_runner.hpp"

#include "core/capture_destination.hpp"

using core::CaptureDestinationContext;
using core::appendImageSubdirectory;
using core::quoteWin32CommandLineArg;
using core::resolveCaptureImageDirectory;

TEST_CASE(CaptureDestination_UsesForwardedDesktopDirWithHighestPriority) {
    CaptureDestinationContext context{};
    context.forwardedDesktopDir = L"C:\\Users\\Student\\OneDrive\\Desktop";
    context.shellUserDesktopDir = L"C:\\Users\\Other\\Desktop";
    context.currentProcessDesktopDir = L"C:\\Users\\Admin\\Desktop";
    context.isCrossAccountElevation = true;

    EXPECT_EQ(
        resolveCaptureImageDirectory(context),
        std::wstring(L"C:\\Users\\Student\\OneDrive\\Desktop\\image"));
}

TEST_CASE(CaptureDestination_UsesShellUserDesktopUnderDirectOtsElevation) {
    CaptureDestinationContext context{};
    context.shellUserDesktopDir = L"C:\\Users\\StandardUser\\Desktop\\";
    context.currentProcessDesktopDir = L"C:\\Users\\Admin\\Desktop";
    context.isCrossAccountElevation = true;

    EXPECT_EQ(
        resolveCaptureImageDirectory(context),
        std::wstring(L"C:\\Users\\StandardUser\\Desktop\\image"));
}

TEST_CASE(CaptureDestination_NeverFallsBackToAdminDesktopWhenOtsResolutionFails) {
    CaptureDestinationContext context{};
    context.currentProcessDesktopDir = L"C:\\Users\\Admin\\Desktop";
    context.isCrossAccountElevation = true;

    EXPECT_EQ(resolveCaptureImageDirectory(context), std::wstring{});
}

TEST_CASE(CaptureDestination_UsesCurrentProcessDesktopForSameUserOrStandardMode) {
    CaptureDestinationContext context{};
    context.currentProcessDesktopDir = L"C:\\Users\\Alice\\Desktop";
    context.isCrossAccountElevation = false;

    EXPECT_EQ(
        resolveCaptureImageDirectory(context),
        std::wstring(L"C:\\Users\\Alice\\Desktop\\image"));
}

TEST_CASE(CaptureDestination_ReturnsEmptyWhenAllDesktopSourcesMissing) {
    CaptureDestinationContext context{};
    EXPECT_EQ(resolveCaptureImageDirectory(context), std::wstring{});
    EXPECT_EQ(appendImageSubdirectory(L""), std::wstring{});
}

TEST_CASE(CaptureDestination_QuotesWin32CommandLinePathsSafely) {
    EXPECT_EQ(
        quoteWin32CommandLineArg(L"C:\\Users\\Van Thanh\\OneDrive - Org\\Desktop"),
        std::wstring(L"\"C:\\Users\\Van Thanh\\OneDrive - Org\\Desktop\""));

    // Trailing backslash must be doubled so closing quote is not escaped.
    EXPECT_EQ(
        quoteWin32CommandLineArg(L"C:\\Users\\Alice\\Desktop\\"),
        std::wstring(L"\"C:\\Users\\Alice\\Desktop\\\\\""));

    // Embedded quotes and preceding backslashes must be escaped per CommandLineToArgvW rules.
    EXPECT_EQ(
        quoteWin32CommandLineArg(L"C:\\Path\\\"Quoted\""),
        std::wstring(L"\"C:\\Path\\\\\\\"Quoted\\\"\""));
}
