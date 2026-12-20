#include "fileversion.h"

#include <QCryptographicHash>
#include <QFile>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#else
#include <sys/stat.h>
#endif

QString fileVersion(const QString &path)
{
#ifdef Q_OS_WIN
    const auto file = CreateFileW(reinterpret_cast<LPCWSTR>(path.utf16()), FILE_READ_ATTRIBUTES,
                                  FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                  nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return {};
    BY_HANDLE_FILE_INFORMATION info{};
    FILE_BASIC_INFO basic{};
    const bool valid = GetFileInformationByHandle(file, &info)
        && GetFileInformationByHandleEx(file, FileBasicInfo, &basic, sizeof(basic));
    CloseHandle(file);
    if (!valid)
        return {};
    return QStringLiteral("%1:%2:%3:%4").arg(info.dwVolumeSerialNumber).arg(info.nFileIndexHigh)
        .arg(info.nFileIndexLow).arg(basic.ChangeTime.QuadPart);
#else
    struct stat info{};
    if (::stat(QFile::encodeName(path).constData(), &info) != 0)
        return {};
#ifdef Q_OS_MACOS
    const auto changed = info.st_ctimespec;
#else
    const auto changed = info.st_ctim;
#endif
    return QStringLiteral("%1:%2:%3:%4").arg(info.st_dev).arg(info.st_ino)
        .arg(changed.tv_sec).arg(changed.tv_nsec);
#endif
}

QByteArray fileDigest(const QString &path)
{
    QFile file(path);
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!file.open(QFile::ReadOnly) || !hash.addData(&file))
        return {};
    return hash.result();
}
