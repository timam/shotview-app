#include "photoprovider.h"
#include "imaging/imaging.h"
#include <QCryptographicHash>
#include <QColorSpace>
#include <QSurfaceFormat>
#include <QDir>
#include <QSaveFile>
#include <QStandardPaths>
#include <QPainter>
#include <QThread>
#include <QTransform>
#include <QUrl>
#include <QtConcurrentRun>
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <functional>
#include <vector>

QImage displayImage(QImage image, const QColorSpace &target)
{
    if (target.isValid() && !image.isNull() && image.colorSpace() != target)
        image.convertToColorSpace(target);
    return image;
}

QColor frameColor(const QImage &photo)
{
    // A filmstrip thumbnail shows only the photo's middle, so judge the edges there.
    const QSize area(24, 17);
    auto small = photo.scaled(area, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    small = small.copy(QRect(QPoint((small.width() - area.width()) / 2, (small.height() - area.height()) / 2), area));
    small = displayImage(small.convertToFormat(QImage::Format_RGB32), QColorSpace::SRgb);

    struct Hue {
        float weight = 0, red = 0, green = 0, blue = 0;
    };
    std::array<Hue, 12> hues;
    std::vector<float> edges;
    float colorfulness = 0;
    for (int y = 0; y < area.height(); ++y) {
        for (int x = 0; x < area.width(); ++x) {
            const auto pixel = small.pixelColor(x, y);
            if (x == 0 || y == 0 || x == area.width() - 1 || y == area.height() - 1)
                edges.push_back(qGray(pixel.rgb()) / 255.f);
            const float chroma = pixel.hsvSaturationF() * pixel.valueF();
            colorfulness += chroma / (area.width() * area.height());
            if (chroma <= 0)
                continue;
            auto &hue = hues[int(pixel.hueF() * hues.size()) % hues.size()];
            hue.weight += chroma * chroma;
            hue.red += chroma * pixel.redF();
            hue.green += chroma * pixel.greenF();
            hue.blue += chroma * pixel.blueF();
        }
    }
    const auto &main = *std::ranges::max_element(hues, {}, &Hue::weight);
    const float peak = std::max({main.red, main.green, main.blue, 1e-6f});
    const auto hue = std::max(0.f, QColor::fromRgbF(main.red / peak, main.green / peak, main.blue / peak).hueF());
    // Hold the strength of the color steady, and stop before a light frame washes out to white.
    const float strength = std::min(.32f, 1.2f * colorfulness);

    QColor best;
    float distance = -1;
    for (float lightness = .55f; lightness <= std::min(.95f, 1 - strength / 2); lightness += .02f) {
        const auto color = QColor::fromHslF(hue, std::min(1.f, strength / (2 - 2 * lightness)), lightness);
        const float gray = qGray(color.rgb()) / 255.f;
        // Three quarters of the edge must differ at least this much. Below .5, the backdrop is too close.
        auto gaps = edges;
        std::ranges::transform(gaps, gaps.begin(), [gray](float edge) { return std::abs(gray - edge); });
        std::ranges::nth_element(gaps, gaps.begin() + gaps.size() / 4);
        if (gray >= .5f && gaps[gaps.size() / 4] > distance) {
            distance = gaps[gaps.size() / 4];
            best = color;
        }
    }
    return best;
}

QImage calmPhoto(QImage photo)
{
    photo.convertTo(QImage::Format_RGB32);
    static const auto linear = [] {
        std::array<float, 256> values;
        for (int i = 0; i < 256; ++i)
            values[i] = i <= 10 ? i / 255.f / 12.92f : std::pow((i / 255.f + .055f) / 1.055f, 2.4f);
        return values;
    }();
    static const auto encoded = [] {
        std::array<uchar, 4097> values;
        for (int i = 0; i <= 4096; ++i) {
            const float value = i / 4096.f;
            values[i] = uchar(255 * (value <= .0031308f ? 12.92f * value : 1.055f * std::pow(value, 1 / 2.4f) - .055f));
        }
        return values;
    }();
    // Shadows keep their light. Above them it flattens toward the brightest that white still stands out on.
    static const auto eased = [] {
        constexpr float shadow = .05f;
        constexpr float brightest = .172f;
        std::array<float, 1025> values;
        for (int i = 0; i <= 1024; ++i) {
            const float light = i / 1024.f;
            values[i] = light < shadow ? light
                                       : shadow + (brightest - shadow) * (1 - std::exp((shadow - light) / .55f))
                    / (1 - std::exp((shadow - 1) / .55f));
        }
        return values;
    }();
    for (int y = 0; y < photo.height(); ++y) {
        auto *line = reinterpret_cast<QRgb *>(photo.scanLine(y));
        for (int x = 0; x < photo.width(); ++x) {
            const float red = linear[qRed(line[x])];
            const float green = linear[qGreen(line[x])];
            const float blue = linear[qBlue(line[x])];
            const float light = .2126f * red + .7152f * green + .0722f * blue;
            if (light < .05f)
                continue;
            const float target = eased[int(std::min(1.f, light) * 1024)];
            // A little more color makes up for the lost light.
            const auto ease = [&](float value) {
                const float result = (value * target / light - target) * 1.18f + target;
                return encoded[int(std::clamp(result, 0.f, 1.f) * 4096)];
            };
            line[x] = qRgb(ease(red), ease(green), ease(blue));
        }
    }
    return photo;
}

QImage softImage(const QImage &photo)
{
    if (photo.isNull())
        return {};
    const QSize size(144, 98);
    const auto filled = photo.scaled(size, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    QImage image(size, QImage::Format_RGB32);
    image.fill(QColor("#0d0e13"));
    QPainter(&image).drawImage((size.width() - filled.width()) / 2, (size.height() - filled.height()) / 2, filled);
    // Three box blurs across and three down, turning the picture over after each.
    constexpr int radius = 10;
    constexpr int span = 2 * radius + 1;
    for (int pass = 0; pass < 6; ++pass) {
        for (int y = 0; y < image.height(); ++y) {
            auto *line = reinterpret_cast<QRgb *>(image.scanLine(y));
            const std::vector<QRgb> sharp(line, line + image.width());
            for (int x = 0; x < image.width(); ++x) {
                int red = radius, green = radius, blue = radius;
                for (int at = x - radius; at <= x + radius; ++at) {
                    const auto pixel = sharp[std::clamp(at, 0, image.width() - 1)];
                    red += qRed(pixel);
                    green += qGreen(pixel);
                    blue += qBlue(pixel);
                }
                line[x] = qRgb(red / span, green / span, blue / span);
            }
        }
        image = image.transformed(QTransform(0, 1, 1, 0, 0, 0));
    }
    for (int y = 0; y < image.height(); ++y) {
        auto *line = reinterpret_cast<QRgb *>(image.scanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            const double gray = .213 * qRed(line[x]) + .715 * qGreen(line[x]) + .072 * qBlue(line[x]);
            // Saturation 1.15. Above 226, white text under the dark layer drops below a contrast of 4.5 to 1.
            const auto richer = [gray](int value) { return std::clamp(qRound(gray + 1.15 * (value - gray)), 0, 226); };
            line[x] = qRgb(richer(qRed(line[x])), richer(qGreen(line[x])), richer(qBlue(line[x])));
        }
    }
    image.setColorSpace(photo.colorSpace());
    return image;
}

namespace {
QImage calmCopy(QImage photo, const QUrl &shipped, const QSize &wanted, const QColorSpace &target)
{
    if (shipped.isLocalFile() || shipped.scheme() == "qrc")
        photo.load(shipped.isLocalFile() ? shipped.toLocalFile() : ':' + shipped.path());
    if (photo.isNull())
        return photo;
    if (!wanted.isEmpty() && (wanted.width() < photo.width() || wanted.height() < photo.height()))
        photo = photo.scaled(wanted, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    if (photo.hasAlphaChannel()) {
        QImage page(photo.size(), QImage::Format_RGB32);
        page.setColorSpace(photo.colorSpace());
        page.fill(QColor("#0d0e13"));
        QPainter(&page).drawImage(0, 0, photo);
        photo = page;
    }
    return calmPhoto(displayImage(std::move(photo), target));
}

QImage thumbnail(const QString &id, const QSize &wanted, const QString &cachePath, const QColorSpace &target)
{
    const bool soft = id.startsWith("soft/");
    const auto key = QByteArray::fromBase64(id.section('/', soft ? 2 : 1).toLatin1(), QByteArray::Base64UrlEncoding);
    const auto name = QCryptographicHash::hash(key, QCryptographicHash::Sha256).toHex() + ".png";
    const auto file = QDir(cachePath).filePath(QString::fromLatin1(name));
    const auto path = QString::fromUtf8(key).section('/', 2);
    QImage image;
    const bool saved = !cachePath.isEmpty() && image.load(file, "PNG");
#ifdef Q_OS_MACOS
    // Anything else would wait for the whole photo to download, and hold up the thumbnails behind it.
    if (!saved)
        image = Imaging::cloudThumbnail(path, {320, 320});
#endif
    if (id.startsWith("quick-")) {
        if (!saved && image.isNull())
            image = Imaging::storedThumbnail(path);
        if (image.isNull()) {
            // Nothing to show yet, which is not an error.
            image = QImage(1, 1, QImage::Format_ARGB32);
            image.fill(Qt::transparent);
        }
    } else if (!saved) {
        QString error;
        if (image.isNull() && Imaging::isRaw(path))
            image = Imaging::rawPreview(path, {320, 320});
        if (image.isNull())
            image = Imaging::load(path, {320, 320}, &error);
        if (!cachePath.isEmpty() && !image.isNull()) {
            QSaveFile out(file);
            // Light compression: five times faster than the default, for a file about as small.
            if (out.open(QIODevice::WriteOnly) && image.save(&out, "PNG", 80) && out.commit()) {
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
    if (soft) {
        if (image.isNull()) {
            // The backdrop stays flat, which is not an error either.
            image = QImage(1, 1, QImage::Format_ARGB32);
            image.fill(Qt::transparent);
            return image;
        }
        return displayImage(softImage(image), target);
    }
    if (image.isNull()) {
        image = QImage(64, 64, QImage::Format_RGB32);
        image.fill(QColor("#3c4045"));
    }
    if (id.startsWith("frame-")) {
        // One pixel of color around a clear middle, for a BorderImage.
        QImage frame(3, 3, QImage::Format_ARGB32);
        frame.fill(frameColor(image));
        frame.setPixelColor(1, 1, Qt::transparent);
        frame.setColorSpace(QColorSpace::SRgb);
        return displayImage(std::move(frame), target);
    }
    // A few pixels stretched over a control make a soft glow in the photo's own colours.
    if (wanted.width() > 0 && wanted.width() < image.width())
        image = image.scaled(wanted, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    return displayImage(std::move(image), target);
}

class ThumbnailResponse final : public QQuickImageResponse, public QRunnable
{
public:
    explicit ThumbnailResponse(std::function<QImage()> load) : load(std::move(load))
    {
        // The engine deletes it after finished().
        setAutoDelete(false);
    }
    void run() override
    {
        if (!cancelled)
            image = load();
        emit finished();
    }
    void cancel() override { cancelled = true; }
    QQuickTextureFactory *textureFactory() const override
    {
        return QQuickTextureFactory::textureFactoryForImage(image);
    }
private:
    std::function<QImage()> load;
    QImage image;
    std::atomic_bool cancelled = false;
};
}

PhotoProvider::PhotoProvider(std::shared_ptr<DisplayFrame> frame)
    : QQuickImageProvider(Image), current(std::move(frame))
{
}

QImage PhotoProvider::requestImage(const QString &, QSize *size, const QSize &)
{
    QMutexLocker lock(&current->mutex);
    if (size)
        *size = current->image.size();
    return displayImage(current->image, current->target);
}

ThumbnailProvider::ThumbnailProvider(std::shared_ptr<DisplayFrame> frame) : current(std::move(frame))
{
    // Enough to keep up with a fast swipe, while leaving room to decode the open photo.
    pool.setMaxThreadCount(std::clamp(QThread::idealThreadCount() / 2, 1, 4));
    quickPool.setMaxThreadCount(2);
    const auto root = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    if (!root.isEmpty() && QDir(root).mkpath("thumbs"))
        cachePath = QDir(root).filePath("thumbs");
}

QQuickImageResponse *ThumbnailProvider::requestImageResponse(const QString &id, const QSize &wanted)
{
    QMutexLocker lock(&current->mutex);
    if (id.startsWith("calm/")) {
        const QUrl url(QUrl::fromPercentEncoding(id.sliced(5).toUtf8()));
        auto *response = new ThumbnailResponse([photo = current->image, path = current->path, url, wanted,
                                                target = current->target] {
            // Light above white would flatten, so calm the photo's normal version.
            return calmCopy(Imaging::isHdr(photo) ? Imaging::load(path, photo.size(), nullptr) : photo,
                            url, wanted, target);
        });
        pool.start(response, 1);
        return response;
    }
    auto *response = new ThumbnailResponse([id, wanted, path = cachePath, target = current->target] {
        return thumbnail(id, wanted, path, target);
    });
    // Soft colors cover the window, so they don't wait behind the filmstrip.
    (id.startsWith("quick-") ? quickPool : pool).start(response, id.startsWith("soft/"));
    return response;
}
