#include "core/capture_destination.hpp"

namespace core {

std::wstring appendImageSubdirectory(std::wstring_view desktopDir) {
    if (desktopDir.empty()) {
        return {};
    }

    std::wstring result(desktopDir);
    if (result.back() != L'\\' && result.back() != L'/') {
        result.push_back(L'\\');
    }
    result += L"image";
    return result;
}

std::wstring resolveCaptureImageDirectory(const CaptureDestinationContext& ctx) {
    if (!ctx.forwardedDesktopDir.empty()) {
        return appendImageSubdirectory(ctx.forwardedDesktopDir);
    }

    if (ctx.isCrossAccountElevation) {
        if (!ctx.shellUserDesktopDir.empty()) {
            return appendImageSubdirectory(ctx.shellUserDesktopDir);
        }
        // FR-006: Never fall back to a separate Administrator account's Desktop.
        return {};
    }

    if (!ctx.currentProcessDesktopDir.empty()) {
        return appendImageSubdirectory(ctx.currentProcessDesktopDir);
    }

    return {};
}

std::wstring quoteWin32CommandLineArg(std::wstring_view arg) {
    std::wstring out;
    out.reserve(arg.size() + 4);
    out.push_back(L'"');

    size_t backslashCount = 0;
    for (wchar_t ch : arg) {
        if (ch == L'\\') {
            ++backslashCount;
        } else if (ch == L'"') {
            out.append(backslashCount * 2 + 1, L'\\');
            out.push_back(L'"');
            backslashCount = 0;
        } else {
            if (backslashCount > 0) {
                out.append(backslashCount, L'\\');
                backslashCount = 0;
            }
            out.push_back(ch);
        }
    }

    if (backslashCount > 0) {
        out.append(backslashCount * 2, L'\\');
    }

    out.push_back(L'"');
    return out;
}

}  // namespace core
