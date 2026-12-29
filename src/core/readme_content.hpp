#pragma once

#include <string>
#include <string_view>

namespace core {

// Returns the complete UTF-8 (with BOM) CRLF bilingual usage guide for readme.txt
// with Vietnamese instructions first and English instructions second.
std::string buildBilingualReadmeUtf8Bytes();

// Returns "<directory of executablePath>readme.txt", or empty string if executablePath
// does not contain a directory separator.
std::wstring buildSiblingReadmePath(std::wstring_view executablePath);

}  // namespace core
