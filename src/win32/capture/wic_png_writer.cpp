#include "win32/capture/wic_png_writer.hpp"

#include <wincodec.h>

#include "win32/system/raii_handles.hpp"

namespace win32 {

namespace {

bool createOutputStream(
    IWICImagingFactory* factory,
    const std::wstring& fullPath,
    ComPtr<IWICStream>& stream) noexcept {
    if (FAILED(factory->CreateStream(stream.put()))) {
        return false;
    }

    return SUCCEEDED(stream->InitializeFromFilename(fullPath.c_str(), GENERIC_WRITE));
}

bool createPngEncoder(
    IWICImagingFactory* factory,
    IWICStream* stream,
    ComPtr<IWICBitmapEncoder>& encoder) noexcept {
    if (FAILED(factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, encoder.put()))) {
        return false;
    }

    return SUCCEEDED(encoder->Initialize(stream, WICBitmapEncoderNoCache));
}

bool encodeBitmapFrame(
    IWICBitmapEncoder* encoder,
    IWICBitmap* wicBitmap,
    const BitmapSurface& surface) noexcept {
    ComPtr<IWICBitmapFrameEncode> frame;
    if (FAILED(encoder->CreateNewFrame(frame.put(), nullptr))) {
        return false;
    }

    if (FAILED(frame->Initialize(nullptr))) {
        return false;
    }

    if (FAILED(frame->SetSize(surface.width, surface.height))) {
        return false;
    }

    WICPixelFormatGUID pixelFormat = GUID_WICPixelFormat24bppBGR;
    if (FAILED(frame->SetPixelFormat(&pixelFormat))) {
        return false;
    }

    if (FAILED(frame->WriteSource(wicBitmap, nullptr))) {
        return false;
    }

    return SUCCEEDED(frame->Commit());
}

}  // namespace

bool saveBitmapAsPng(const BitmapSurface& surface, const std::wstring& fullPath) noexcept {
    if (surface.bitmap == nullptr || surface.width == 0 || surface.height == 0 || fullPath.empty()) {
        return false;
    }

    ComPtr<IWICImagingFactory> factory;
    const HRESULT factoryResult = CoCreateInstance(
        CLSID_WICImagingFactory,
        nullptr,
        CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(factory.put()));
    if (FAILED(factoryResult)) {
        return false;
    }

    ComPtr<IWICBitmap> wicBitmap;
    const HRESULT bitmapResult = factory->CreateBitmapFromHBITMAP(
        surface.bitmap,
        nullptr,
        WICBitmapIgnoreAlpha,
        wicBitmap.put());
    if (FAILED(bitmapResult)) {
        return false;
    }

    ComPtr<IWICStream> stream;
    if (!createOutputStream(factory.get(), fullPath, stream)) {
        return false;
    }

    ComPtr<IWICBitmapEncoder> encoder;
    if (!createPngEncoder(factory.get(), stream.get(), encoder)) {
        return false;
    }

    if (!encodeBitmapFrame(encoder.get(), wicBitmap.get(), surface)) {
        return false;
    }

    return SUCCEEDED(encoder->Commit());
}

}  // namespace win32
