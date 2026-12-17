#include "platform/motion.h"

#include <QColorSpace>
#include <QDir>
#include <QFile>
#include <QScopeGuard>
#include <qt_windows.h>
#include <shlobj.h>
#include <wrl/client.h>

bool reducedMotion()
{
    BOOL enabled = TRUE;
    return SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &enabled, 0) && !enabled;
}

bool recycleFile(const QString &path)
{
    using Microsoft::WRL::ComPtr;
    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED)))
        return false;
    const auto cleanup = qScopeGuard([] { CoUninitialize(); });

    // Ask the parent for its dedicated recycle operation. A generic shell delete
    // can delete permanently on a volume with no Recycle Bin.
    const auto native = QDir::toNativeSeparators(path).toStdWString();
    ComPtr<IShellItem> item, parent, bin, recycled;
    ComPtr<ITransferSource> source;
    return SUCCEEDED(SHCreateItemFromParsingName(native.c_str(), nullptr, IID_PPV_ARGS(&item)))
        && SUCCEEDED(item->GetParent(&parent))
        && SUCCEEDED(parent->BindToHandler(nullptr, BHID_Transfer, IID_PPV_ARGS(&source)))
        && SUCCEEDED(SHGetKnownFolderItem(FOLDERID_RecycleBinFolder, KF_FLAG_DEFAULT, nullptr,
                                           IID_PPV_ARGS(&bin)))
        && SUCCEEDED(source->RecycleItem(item.Get(), bin.Get(), TSF_NORMAL, &recycled))
        && recycled;
}


// Match the selected monitor's SDR profile, including wide-gamut RGB monitors.
QColorSpace monitorProfile(const QString &device)
{
    const auto name = device.toStdWString();
    const HDC dc = CreateDCW(L"DISPLAY", name.c_str(), nullptr, nullptr);
    if (dc) {
        const auto cleanup = qScopeGuard([dc] { DeleteDC(dc); });
        WCHAR path[MAX_PATH]{};
        DWORD length = MAX_PATH;
        if (GetICMProfileW(dc, &length, path)) {
            QFile profile(QString::fromWCharArray(path));
            if (profile.open(QFile::ReadOnly) && profile.size() <= 16 * 1024 * 1024) {
                const auto space = QColorSpace::fromIccProfile(profile.readAll());
                if (space.isValid() && space.colorModel() == QColorSpace::ColorModel::Rgb)
                    return space;
            }
        }
    }
    return QColorSpace::SRgb;
}
