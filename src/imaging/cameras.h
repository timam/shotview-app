#pragma once

#include <QRectF>
#include <QString>

#include <array>

namespace Imaging {

struct Camera {
    QString drawing;     // Its name in assets/cameras without .svg, like "sony/a7-iv". Empty when there is none.
    QString maker, name; // Readable: "Sony", "A7 IV".
};
// The drawing's file name is the camera's name, so a new file needs no other entry. Names must match
// whole: a camera without its own drawing never gets a similar one.
Camera findCamera(const QString &make, const QString &model);

struct CameraArt {
    QRectF bounds;                // Of the shapes, in the drawing's 202 x 153.
    std::array<QString, 3> lines; // Path data: the shapes 2, 1.1 and 0.7 wide.
};
// Empty for a name without a drawing, and for a drawing with anything this can't show.
CameraArt cameraArt(const QString &drawing, const QString &folder = ":/cameras");

} // namespace Imaging
