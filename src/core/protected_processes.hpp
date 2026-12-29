#pragma once

#include <string>
#include <string_view>

namespace core {

std::wstring toLowerAscii(std::wstring_view input);

bool isProtectedSystemProcess(std::wstring_view imageName);

bool isProtectedDiskFreezeProcess(
    std::wstring_view imageName,
    std::wstring_view executablePath = {});

bool isProtectedWindowsSystemPath(std::wstring_view executablePath);
bool isGenericHostProcess(std::wstring_view imageName);
bool isUwpFrameHostProcess(std::wstring_view imageName);
bool isConsoleHostProcess(std::wstring_view imageName);
bool isShellDesktopWindowClass(std::wstring_view className);
bool isFileExplorerFolderClass(std::wstring_view className);

}  // namespace core
