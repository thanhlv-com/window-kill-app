#pragma once

#include <string>
#include <string_view>

namespace core {

// Returns the UTF-8 (with BOM) CRLF bilingual usage guide (Vietnamese first, English second).
std::string buildBilingualReadmeUtf8Bytes();

// Returns "<directory of executablePath>readme.txt", or empty if executablePath has no directory.
std::wstring buildSiblingReadmePath(std::wstring_view executablePath);

}  // namespace core
