#pragma once

#include <QDateTime>
#include <QLocale>
#include <QString>

namespace Imaging {

// Display text. Empty when the photo does not record the value.
struct PhotoInfo {
    QString taken, camera, lens, iso, aperture, shutter, gps;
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

// Many cameras repeat their make in the model, as in "Canon" and "Canon EOS R5".
inline QString cameraText(const QString &make, const QString &model)
{
    const auto name = model.trimmed();
    return name.startsWith(make.trimmed(), Qt::CaseInsensitive) ? name : (make.trimmed() + ' ' + name).trimmed();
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

} // namespace Imaging
