#pragma once

#include <QString>

namespace Imaging {

// Display text. Empty when the photo does not record the value.
struct PhotoInfo {
    QString camera, lens, iso, aperture, shutter, gps;
};

inline QString apertureText(double fNumber)
{
    return 'F' + QString::number(fNumber, 'g', 2);
}

inline QString shutterText(double seconds)
{
    return seconds < 0.3 ? QString("1/%1 s").arg(qRound(1 / seconds))
                         : QString::number(seconds, 'g', 2) + " s";
}

} // namespace Imaging
