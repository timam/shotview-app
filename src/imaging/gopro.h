#pragma once

#include <QByteArray>
#include <QSize>
#include <QString>

namespace Imaging {

enum class GoProOutput { PreviewRgb, UncompressedDng };

// Return quarter-resolution RGB888 or a complete in-memory DNG for LibRaw.
QByteArray decodeGoPro(const QString &path, QSize sensor, GoProOutput output);

} // namespace Imaging
