#pragma once

#include <QRectF>
#include <QString>

class QWindow;

#ifdef Q_OS_MACOS
// Opens the system share menu for a file, anchored to a rect in the window's logical coordinates.
// Nothing is sent until the user picks a destination in that menu.
void shareFile(const QString &path, QWindow *window, const QRectF &anchor);
#else
inline void shareFile(const QString &, QWindow *, const QRectF &) {}
#endif
