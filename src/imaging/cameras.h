#pragma once

#include <QString>

namespace Imaging {

struct Camera {
    QString drawing;     // Its name in assets/cameras without .svg, like "sony/a7-iv". Empty when there is none.
    QString maker, name; // Readable: "Sony", "A7 IV".
};
// The drawing's file name is the camera's name, so a new file needs no other entry. Names must match
// whole: a camera without its own drawing never gets a similar one.
Camera findCamera(const QString &make, const QString &model);

} // namespace Imaging
