#include "imaging.h"
#include "models/album.h"

#include <QBuffer>
#include <QByteArrayView>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QSaveFile>
#include <QtEndian>

namespace Imaging {
namespace {

constexpr qint64 maxJpegBytes = 256 * 1024 * 1024;

// Preserve the entire JPEG, including unknown metadata and embedded profiles.
// TIFF IFD0 stores orientation as one inline SHORT in the file's byte order.
bool updateOrientation(QByteArray &jpeg, int turns)
{
    if (!jpeg.startsWith("\xff\xd8") || !jpeg.endsWith("\xff\xd9"))
        return false;

    qsizetype offset = 2;
    qsizetype insertAt = 2;
    qsizetype orientationOffset = -1;
    bool little = false;
    while (offset + 4 <= jpeg.size()) {
        if (uchar(jpeg[offset]) != 0xff)
            return false;
        const auto marker = uchar(jpeg[offset + 1]);
        if (marker == 0xda) // Start of compressed scan data.
            break;
        const auto length = qFromBigEndian<quint16>(jpeg.constData() + offset + 2);
        if (length < 2 || offset + 2 + length > jpeg.size())
            return false;
        const auto payload = QByteArrayView(jpeg).sliced(offset + 4, length - 2);
        if (marker == 0xe0)
            insertAt = offset + 2 + length;
        if (marker == 0xe2 && payload.startsWith("MPF"))
            return false;
        if (marker == 0xe1 && payload.startsWith("Exif")) {
            if (orientationOffset >= 0 || payload.size() < 14 || payload[4] || payload[5])
                return false;
            const auto tiff = payload.sliced(6);
            little = tiff.startsWith("II");
            if (!little && !tiff.startsWith("MM"))
                return false;
            const auto read16 = [little](const char *p) {
                return little ? qFromLittleEndian<quint16>(p) : qFromBigEndian<quint16>(p);
            };
            const auto read32 = [little](const char *p) {
                return little ? qFromLittleEndian<quint32>(p) : qFromBigEndian<quint32>(p);
            };
            const qsizetype ifd = read32(tiff.data() + 4);
            if (read16(tiff.data() + 2) != 42 || ifd < 8 || ifd + 2 > tiff.size())
                return false;
            const int count = read16(tiff.data() + ifd);
            if (ifd + 2 + count * 12 + 4 > tiff.size())
                return false;
            for (int i = 0; i < count; ++i) {
                const auto *entry = tiff.data() + ifd + 2 + i * 12;
                if (read16(entry) != 0x0112)
                    continue;
                if (orientationOffset >= 0 || read16(entry + 2) != 3 || read32(entry + 4) != 1)
                    return false;
                orientationOffset = entry + 8 - jpeg.constData();
            }
            // Adding a tag to an existing directory risks invalidating maker-note offsets.
            if (orientationOffset < 0)
                return false;
        }
        offset += 2 + length;
    }
    if (offset + 4 > jpeg.size())
        return false;
    if (orientationOffset < 0) {
        // One big-endian EXIF directory with a single orientation entry.
        jpeg.insert(insertAt, QByteArray::fromHex(
            "ffe100224578696600004d4d002a00000008000101120003000000010001000000000000"));
        orientationOffset = insertAt + 28;
    }
    auto *value = jpeg.data() + orientationOffset;
    auto orientation = little ? qFromLittleEndian<quint16>(value) : qFromBigEndian<quint16>(value);
    if (orientation < 1 || orientation > 8)
        return false;
    constexpr quint16 rotated[] = {0, 6, 7, 8, 5, 2, 3, 4, 1};
    for (int i = 0; i < turns; ++i)
        orientation = rotated[orientation];
    if (little)
        qToLittleEndian(orientation, value);
    else
        qToBigEndian(orientation, value);
    return true;
}

} // namespace

bool canSave(const QString &path)
{
    const QFileInfo file(path);
    const auto type = file.suffix().toLower();
    return (type == "jpg" || type == "jpeg" || type == "jpe" || type == "jfif")
        && file.isFile() && !file.isSymLink() && file.isWritable() && file.size() <= maxJpegBytes;
}

bool saveRotation(const Photo &photo, int clockwiseDegrees, QString *error)
{
    const auto &path = photo.path;
    if (error)
        error->clear();
    const auto fail = [error](const QString &message) {
        if (error)
            *error = message;
        return false;
    };
    if (!canSave(path) || clockwiseDegrees % 90)
        return fail("Saving requires a writable JPEG and a quarter-turn rotation.");
    const QString changed = "The file changed. Reopen it before saving.";
    if (!photo.unchanged())
        return fail(changed);
    QFile input(path);
    if (!input.open(QFile::ReadOnly))
        return fail(input.errorString());
    const QByteArray original = input.read(maxJpegBytes + 1);
    if (original.size() > maxJpegBytes || original.size() != input.size())
        return fail("Cannot read the complete JPEG.");
    input.close();
    const int turns = (clockwiseDegrees / 90 % 4 + 4) % 4;
    if (!turns)
        return true;
    auto updated = original;
    if (!updateOrientation(updated, turns))
        return fail("This JPEG's EXIF layout cannot be safely rotated.");
    QBuffer buffer(&updated);
    buffer.open(QIODevice::ReadOnly);
    QImageReader reader(&buffer, "jpeg");
    reader.setScaledSize({1, 1});
    if (reader.read().isNull())
        return fail("Cannot verify the rotated JPEG.");

    QSaveFile output(path);
    if (!output.open(QFile::WriteOnly) || output.write(updated) != updated.size())
        return fail(output.errorString());
    if (!canSave(path) || !input.open(QFile::ReadOnly) || input.size() != original.size())
        return fail(changed);
    QByteArrayView remaining(original);
    while (!remaining.isEmpty()) {
        const auto block = input.read(1024 * 1024);
        if (block.isEmpty() || !remaining.startsWith(block))
            return fail(changed);
        remaining = remaining.sliced(block.size());
    }
    if (!input.atEnd())
        return fail(changed);
    input.close();
    if (!photo.unchanged())
        return fail(changed);
    if (!output.commit())
        return fail(output.errorString());
    return true;
}

} // namespace Imaging
