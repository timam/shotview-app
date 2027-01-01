#pragma once

#include <QColor>
#include <QQuickImageProvider>
#include <QMutex>
#include <QColorSpace>
#include <QSurfaceFormat>
#include <QThreadPool>

#include <memory>

QImage displayImage(QImage image, const QColorSpace &target);

// The photo's main color, light or deep enough to stand out from its edges and the dark backdrop.
QColor frameColor(const QImage &photo);

// The photo with its bright parts eased down, so that white text on it has a contrast of 4.5 to 1.
QImage calmPhoto(QImage photo);

// A small blurred copy that is stretched into the photo's soft colors. White stays readable on it.
QImage softImage(const QImage &photo);

struct DisplayFrame {
    QMutex mutex;
    QImage image;
    QString path;
    QColorSpace target = QSurfaceFormat::defaultFormat().colorSpace();
};

// The open photo, already decoded.
class PhotoProvider final : public QQuickImageProvider
{
public:
    explicit PhotoProvider(std::shared_ptr<DisplayFrame> frame);
    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;
private:
    std::shared_ptr<DisplayFrame> current;
};

// Loads several thumbnails at once, and skips those that left the screen before their turn.
// soft/ before a thumbnail's ID gives its soft colors.
// calm/ and an encoded URL give a calm copy of the open photo, or of one that ships with ShotView.
class ThumbnailProvider final : public QQuickAsyncImageProvider
{
public:
    explicit ThumbnailProvider(std::shared_ptr<DisplayFrame> frame);
    QQuickImageResponse *requestImageResponse(const QString &id, const QSize &requestedSize) override;
private:
    std::shared_ptr<DisplayFrame> current;
    QString cachePath;
    QThreadPool pool;
    // The camera's own small pictures take a few milliseconds and never wait behind a full decode.
    QThreadPool quickPool;
};
