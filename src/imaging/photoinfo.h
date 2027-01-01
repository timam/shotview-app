#pragma once

#include <QDateTime>
#include <QLocale>
#include <QPointF>
#include <QSize>
#include <QString>

namespace Imaging {

// Display text, and make and model as written. Empty when the photo does not record the value.
struct PhotoInfo {
    QString taken, make, model, lens, iso, aperture, shutter;
    QPointF place; // (longitude, latitude), null when there is none.
    QSize size;    // As the file writes it, turned upright. It can be another than the one on screen.
};

inline QString dateText(const QDateTime &date)
{
    if (!date.isValid())
        return {};
    const QLocale locale;
    return locale.toString(date.date(), "d MMM yyyy") + ", " + locale.toString(date.time(), QLocale::ShortFormat);
}

// EXIF writes 2026:08:24 19:42:05, in the camera's own time. Cameras without a clock write zeros.
inline QString exifDateText(const QString &date)
{
    return dateText(QDateTime::fromString(date.trimmed(), "yyyy:MM:dd HH:mm:ss"));
}

// The maker as people call it. Empty for Apple, whose model names say enough.
inline QString makerName(const QString &make)
{
    if (make == "NIKON CORPORATION")
        return "Nikon";
    if (make == "SONY")
        return "Sony";
    if (make == "OLYMPUS IMAGING CORP.")
        return "Olympus";
    if (make == "LEICA CAMERA AG")
        return "Leica";
    return make == "Apple" ? QString() : make;
}

// EXIF's unsigned degrees with their N, S, E or W, as (longitude, latitude). Null when out of range.
// Cameras without a fix can write exact zeros, which is the null point too.
inline QPointF placeAt(double latitude, const QString &latitudeRef, double longitude,
                       const QString &longitudeRef)
{
    // Written so that NaN fails too.
    if (!(latitude >= 0 && latitude <= 90 && longitude >= 0 && longitude <= 180))
        return {};
    return {longitudeRef.startsWith('W') ? -longitude : longitude,
            latitudeRef.startsWith('S') ? -latitude : latitude};
}

inline QString apertureText(double fNumber)
{
    return QStringLiteral("ƒ/") + QString::number(fNumber, 'g', 2);
}

inline QString shutterText(double seconds)
{
    return seconds < 0.3 ? QString("1/%1").arg(qRound(1 / seconds))
                         : QString::number(seconds, 'g', 2) + " s";
}

// True when the picture is sharp enough for the view. A little enlarging doesn't show.
inline bool longEnough(QSize picture, QSize bounds, QSize original)
{
    const auto edge = [](QSize size) { return qint64(qMax(size.width(), size.height())); };
    return edge(picture) * 10 >= qMin(edge(bounds), edge(original)) * 9;
}

// True when it also has the photo's shape, so that nothing is cut off or framed in black.
inline bool covers(QSize picture, QSize bounds, QSize original)
{
    const auto expected = qint64(picture.height()) * original.width();
    return !picture.isEmpty() && longEnough(picture, bounds, original)
        && qAbs(qint64(picture.width()) * original.height() - expected) * 50 <= expected;
}

// True when a size written in a RAW is the photo's own, and not a preview's or a made-up one.
// The decoders know the photo's size up to its border, and can miss a pixel or two.
inline bool isWhole(QSize written, QSize decoded)
{
    return covers(written, decoded, decoded) && written.width() <= decoded.width() + 8
        && written.height() <= decoded.height() + 8;
}

// False when the sensor's data runs past the end of a RAW file, or its length is unknown.
// Whole Fujifilm files claim 16 bytes too many.
inline bool holdsData(qint64 offset, qint64 length, qint64 fileSize)
{
    return length > 0 && offset <= fileSize + 1024 - length;
}

} // namespace Imaging
