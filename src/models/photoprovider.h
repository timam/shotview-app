#pragma once

#include <QQuickImageProvider>
#include <QMutex>
#include <QColorSpace>
#include <QSurfaceFormat>

QImage displayImage(QImage image, const QColorSpace &target);

struct DisplayFrame {
    QMutex mutex;
    QImage image;
    QColorSpace target = QSurfaceFormat::defaultFormat().colorSpace();
};

class PhotoProvider final : public QQuickImageProvider
{
public:
    explicit PhotoProvider(std::shared_ptr<DisplayFrame> frame);
    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;
private:
    std::shared_ptr<DisplayFrame> current;
    QString cachePath;
};
