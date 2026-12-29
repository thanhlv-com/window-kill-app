#pragma once

namespace win32 {

// Creates or unconditionally overwrites "readme.txt" in the same directory as
// the running executable with the bilingual (Vietnamese-first, English-second) guide.
// Fails silently (returns false) with zero UI if the directory or file cannot be written.
bool writeBilingualReadmeNextToExe() noexcept;

}  // namespace win32
