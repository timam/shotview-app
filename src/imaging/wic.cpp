#include <QColorSpace>
#include <QImage>
#include <QScopeGuard>
#include <QString>
#include <qt_windows.h>
#include <wincodec.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

namespace Imaging {

// Ask Windows for its installed HEIF/AVIF decoder on the calling worker thread.
QImage decodeWic(const QString &path)
{
    const auto initialized = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (FAILED(initialized) && initialized != RPC_E_CHANGED_MODE)
        return {};
    const auto cleanup = qScopeGuard([initialized] {
        if (SUCCEEDED(initialized))
            CoUninitialize();
    });
    ComPtr<IWICImagingFactory> factory;
    ComPtr<IWICBitmapDecoder> decoder;
    ComPtr<IWICBitmapFrameDecode> frame;
    ComPtr<IWICFormatConverter> converter;
    UINT width = 0;
    UINT height = 0;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(factory.GetAddressOf())))
        || FAILED(factory->CreateDecoderFromFilename(path.toStdWString().c_str(), nullptr,
                                                     GENERIC_READ, WICDecodeMetadataCacheOnDemand,
                                                     decoder.GetAddressOf()))
        || FAILED(decoder->GetFrame(0, frame.GetAddressOf()))
        || FAILED(frame->GetSize(&width, &height)) || quint64(width) * height > 64'000'000
        || FAILED(factory->CreateFormatConverter(converter.GetAddressOf()))
        || FAILED(converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppRGBA,
                                        WICBitmapDitherTypeNone, nullptr, 0,
                                        WICBitmapPaletteTypeCustom)))
        return {};

    QImage image(width, height, QImage::Format_RGBA8888);
    if (image.isNull() || FAILED(converter->CopyPixels(nullptr, UINT(image.bytesPerLine()),
                                                        UINT(image.sizeInBytes()), image.bits())))
        return {};
    ComPtr<IWICColorContext> profile;
    UINT count = 0;
    UINT bytes = 0;
    if (SUCCEEDED(factory->CreateColorContext(profile.GetAddressOf()))
        && SUCCEEDED(frame->GetColorContexts(1, profile.GetAddressOf(), &count)) && count == 1
        && SUCCEEDED(profile->GetProfileBytes(0, nullptr, &bytes)) && bytes && bytes < 4 * 1024 * 1024) {
        QByteArray icc(bytes, Qt::Uninitialized);
        if (SUCCEEDED(profile->GetProfileBytes(bytes, reinterpret_cast<BYTE *>(icc.data()), &bytes)))
            image.setColorSpace(QColorSpace::fromIccProfile(icc));
    }
    return image;
}

} // namespace Imaging
