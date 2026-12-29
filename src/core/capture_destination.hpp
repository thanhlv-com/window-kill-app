#pragma once

#include <string>
#include <string_view>

namespace core {

struct CaptureDestinationContext {
    std::wstring forwardedDesktopDir;
    std::wstring shellUserDesktopDir;
    std::wstring currentProcessDesktopDir;
    bool isCrossAccountElevation = false;
};

std::wstring appendImageSubdirectory(std::wstring_view desktopDir);

std::wstring resolveCaptureImageDirectory(const CaptureDestinationContext& context);

std::wstring quoteWin32CommandLineArg(std::wstring_view argument);

}  // namespace core
