#include "core/capture_destination.hpp"

#include <cstddef>

namespace core {

namespace {

constexpr std::wstring_view kImageSubdirectoryName = L"image";
constexpr wchar_t kBackslash = L'\\';
constexpr wchar_t kForwardSlash = L'/';
constexpr wchar_t kDoubleQuote = L'"';
constexpr size_t kQuoteReservePadding = 4;

}  // namespace

std::wstring appendImageSubdirectory(std::wstring_view desktopDir) {
    if (desktopDir.empty()) {
        return {};
    }

    std::wstring result(desktopDir);
    const wchar_t trailingChar = result.back();
    if (trailingChar != kBackslash && trailingChar != kForwardSlash) {
        result.push_back(kBackslash);
    }

    result.append(kImageSubdirectoryName);
    return result;
}

std::wstring resolveCaptureImageDirectory(const CaptureDestinationContext& context) {
    if (!context.forwardedDesktopDir.empty()) {
        return appendImageSubdirectory(context.forwardedDesktopDir);
    }

    if (context.isCrossAccountElevation) {
        if (!context.shellUserDesktopDir.empty()) {
            return appendImageSubdirectory(context.shellUserDesktopDir);
        }

        // Preserve user privacy: never fall back to a separate Administrator account Desktop.
        return {};
    }

    if (!context.currentProcessDesktopDir.empty()) {
        return appendImageSubdirectory(context.currentProcessDesktopDir);
    }

    return {};
}

std::wstring quoteWin32CommandLineArg(std::wstring_view argument) {
    std::wstring quoted;
    quoted.reserve(argument.size() + kQuoteReservePadding);
    quoted.push_back(kDoubleQuote);

    size_t backslashCount = 0;

    for (wchar_t character : argument) {
        if (character == kBackslash) {
            ++backslashCount;
            continue;
        }

        if (character == kDoubleQuote) {
            quoted.append(backslashCount * 2 + 1, kBackslash);
            quoted.push_back(kDoubleQuote);
            backslashCount = 0;
            continue;
        }

        if (backslashCount > 0) {
            quoted.append(backslashCount, kBackslash);
            backslashCount = 0;
        }

        quoted.push_back(character);
    }

    if (backslashCount > 0) {
        quoted.append(backslashCount * 2, kBackslash);
    }

    quoted.push_back(kDoubleQuote);
    return quoted;
}

}  // namespace core
