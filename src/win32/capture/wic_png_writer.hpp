#pragma once

#include <windows.h>

#include <string>

namespace win32 {

struct BitmapSurface {
    HBITMAP bitmap = nullptr;
    UINT width = 0;
    UINT height = 0;
};

// Encodes a GDI bitmap surface into a PNG file using built-in Windows Imaging Component (WIC).
bool saveBitmapAsPng(const BitmapSurface& surface, const std::wstring& fullPath) noexcept;

}  // namespace win32
