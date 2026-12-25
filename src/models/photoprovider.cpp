#include "photoprovider.h"
#include "imaging/imaging.h"
#include <QCryptographicHash>
#include <QColorSpace>
#include <QSurfaceFormat>
#include <QDir>
#include <QSaveFile>
#include <QStandardPaths>
#include <QtConcurrentRun>

QImage displayImage(QImage image, const QColorSpace &target)
{
    if (target.isValid() && !image.isNull() && image.colorSpace() != target)
        image.convertToColorSpace(target);
    return image;
}

PhotoProvider::PhotoProvider(std::shared_ptr<DisplayFrame> frame)
    : QQuickImageProvider(Image), current(std::move(frame))
{
    const auto root = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    if (!root.isEmpty() && QDir(root).mkpath("thumbs"))
        cachePath = QDir(root).filePath("thumbs");
}

QImage PhotoProvider::requestImage(const QString &id, QSize *size, const QSize &wanted)
{
    QMutexLocker lock(&current->mutex);
    if (id.startsWith("current/")) {
        if (size)
            *size = current->image.size();
        return displayImage(current->image, current->target);
    }
    const auto target = current->target;
    lock.unlock();
    const auto key = QByteArray::fromBase64(id.section('/', 1).toLatin1(), QByteArray::Base64UrlEncoding);
    const auto name = QCryptographicHash::hash(key, QCryptographicHash::Sha256).toHex() + ".png";
    const auto file = QDir(cachePath).filePath(QString::fromLatin1(name));
    QImage image;
    if (cachePath.isEmpty() || !image.load(file, "PNG")) {
        QString error;
        const auto path = QString::fromUtf8(key).section('/', 2);
        if (Imaging::isRaw(path))
            image = Imaging::rawPreview(path, {320, 320});
        if (image.isNull())
            image = Imaging::load(path, {320, 320}, &error);
        if (!cachePath.isEmpty() && !image.isNull()) {
            QSaveFile out(file);
            if (out.open(QIODevice::WriteOnly) && image.save(&out, "PNG") && out.commit()) {
                // Prune in batches so scrolling never scans the entire cache for each photo.
                static std::atomic_uint writes{0};
                if (writes++ % 100 == 0) {
                    (void)QtConcurrent::run([dir = QDir(cachePath)] {
                        qint64 bytes = 0;
                        for (const auto &item : dir.entryInfoList({"*.png"}, QDir::Files, QDir::Time)) {
                            bytes += item.size();
                            if (bytes > 256 * 1024 * 1024)
                                QFile::remove(item.absoluteFilePath());
                        }
                    });
                }
            }
        }
    }
    if (image.isNull()) {
        image = QImage(64, 64, QImage::Format_RGB32);
        image.fill(QColor("#3c4045"));
    }
    if (size)
        *size = image.size();
    // A few pixels stretched over a control make a soft glow in the photo's own colours.
    if (wanted.width() > 0 && wanted.width() < image.width())
        image = image.scaled(wanted, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    return displayImage(std::move(image), target);
}
