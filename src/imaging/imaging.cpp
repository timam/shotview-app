#include "imaging.h"

#include <QColorSpace>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QLocale>

#include <libraw/libraw.h>
#include <libheif/heif_cxx.h>
#include <exiv2/exiv2.hpp>

#include <memory>

namespace Imaging {
#ifdef Q_OS_WIN
QImage decodeWic(const QString &path);
#endif

namespace {

const QStringList rawTypes{"arw", "cr2", "cr3", "dng", "nef", "nrw", "orf", "pef", "raf", "raw",
                           "rw2", "sr2", "srw", "3fr", "erf", "iiq", "kdc", "mos", "mrw", "x3f"};
const QStringList heifTypes{"avif", "heic", "heif"};

void fail(QString *error, const QString &message)
{
    if (error)
        *error = message;
}

QImage develop(const QString &path)
{
    // The decoder exceeds the stack available to some Qt worker threads.
    auto raw = std::make_unique<LibRaw>();
    raw->imgdata.params.output_color = 1; // sRGB
#ifdef Q_OS_WIN
    const auto name = path.toStdWString();
#else
    const auto name = QFile::encodeName(path).toStdString();
#endif
    if (raw->open_file(name.c_str()))
        return {};
    const auto &sizes = raw->imgdata.sizes;
    if (qint64(sizes.raw_width) * sizes.raw_height > 128'000'000
        || raw->unpack() || raw->dcraw_process())
        return {};
    int width = 0, height = 0, channels = 0, bits = 0;
    raw->get_mem_image_format(&width, &height, &channels, &bits);
    if (bits != 8 || channels != 3 || qint64(width) * height > 128'000'000)
        return {};
    QImage result(width, height, QImage::Format_RGB888);
    if (result.isNull() || raw->copy_mem_image(result.bits(), result.bytesPerLine(), 0))
        return {};
    return result;
}

QImage decodeHeif(const QString &path)
{
    QFile file(path);
    if (!file.open(QFile::ReadOnly) || file.size() > 256 * 1024 * 1024)
        return {};
    const auto bytes = file.readAll();
    try {
        heif::Context context;
        context.read_from_memory_without_copy(bytes.constData(), bytes.size());
        auto handle = context.get_primary_image_handle();
        if (qint64(handle.get_width()) * handle.get_height() > 64'000'000)
            return {};
        const auto decoded = handle.decode_image(heif_colorspace_RGB, heif_chroma_interleaved_RGBA);
        int stride = 0;
        const auto *pixels = decoded.get_plane(heif_channel_interleaved, &stride);
        QImage image(pixels, decoded.get_width(heif_channel_interleaved),
                     decoded.get_height(heif_channel_interleaved), stride, QImage::Format_RGBA8888);
        const auto profile = decoded.get_raw_color_profile();
        if (!profile.empty()) {
            image.setColorSpace(QColorSpace::fromIccProfile(
                QByteArray(reinterpret_cast<const char *>(profile.data()), profile.size())));
        }
        return image.copy();
    } catch (const heif::Error &) {
        return {};
    }
}

} // namespace

QStringList extensions()
{
    return QStringList{"jpg", "jpeg", "jpe", "jfif", "png", "apng", "bmp", "gif", "webp", "tif",
                       "tiff"} + heifTypes + rawTypes;
}

QImage load(const QString &path, QSize maxSize, QString *error, QSize *originalSize)
{
    if (error)
        error->clear();
    if (originalSize)
        *originalSize = {};
    const auto type = QFileInfo(path).suffix().toLower();
    QImage image;
    if (rawTypes.contains(type)) {
        image = develop(path);
        if (image.isNull())
            fail(error, "Cannot develop this RAW photo. Check the file and LibRaw camera support.");
    } else if (heifTypes.contains(type)) {
        image = decodeHeif(path);
#ifdef Q_OS_WIN
        if (image.isNull())
            image = decodeWic(path);
#endif
        if (image.isNull()) {
            QImageReader reader(path);
            reader.setAutoTransform(true);
            image = reader.read();
#ifdef Q_OS_MACOS
            // The macOS plugin can return a blank canvas when its codec cannot decode.
            if (image.hasAlphaChannel()) {
                bool visible = false;
                for (int y = 0; !visible && y < image.height(); ++y) {
                    for (int x = 0; x < image.width(); ++x) {
                        if (qAlpha(image.pixel(x, y))) {
                            visible = true;
                            break;
                        }
                    }
                }
                if (!visible)
                    image = {};
            }
#endif
        }
        if (image.isNull())
            fail(error, "Cannot open this photo. Check the file and install HEIF/AVIF codecs.");
    } else {
        QImageReader reader(path);
        reader.setAutoTransform(true);
        const auto original = reader.size();
        const bool swapsAxes = reader.transformation().testFlag(
            QImageIOHandler::TransformationRotate90);
        if (!maxSize.isEmpty() && !original.isEmpty()) {
            auto bounds = maxSize;
            if (swapsAxes)
                bounds.transpose();
            if (original.width() > bounds.width() || original.height() > bounds.height())
                reader.setScaledSize(original.scaled(bounds, Qt::KeepAspectRatio));
        }
        image = reader.read();
        if (!image.isNull() && originalSize && !original.isEmpty()) {
            *originalSize = original;
            if (swapsAxes)
                originalSize->transpose();
        }
        if (image.isNull()) {
            fail(error, "Cannot open photo. Check file access and format. " + reader.errorString());
        }
    }
    if (image.isNull())
        return {};
    if (originalSize && originalSize->isEmpty())
        *originalSize = image.size();
    if (!image.colorSpace().isValid())
        image.setColorSpace(QColorSpace::SRgb);
    if (!maxSize.isEmpty() && (image.width() > maxSize.width() || image.height() > maxSize.height()))
        image = image.scaled(maxSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    return image;
}

QString details(const QString &path)
{
    const QFileInfo file(path);
    const auto size = QImageReader(path).size();
    QStringList lines{file.fileName(), QLocale().formattedDataSize(file.size()),
                      QLocale().toString(file.lastModified(), QLocale::ShortFormat)};
    if (!size.isEmpty())
        lines << QString("%1 × %2").arg(size.width()).arg(size.height());
    try {
        // Decoder diagnostics can include private filenames and metadata.
        static const bool quiet = [] {
            Exiv2::LogMsg::setLevel(Exiv2::LogMsg::mute);
            return true;
        }();
        Q_UNUSED(quiet)
        auto photo = Exiv2::ImageFactory::open(std::make_unique<Exiv2::FileIo>(path.toStdString()));
        photo->readMetadata();
        const auto &exif = photo->exifData();
        auto value = [&exif](const char *key) {
            const auto item = exif.findKey(Exiv2::ExifKey(key));
            return item == exif.end() ? QString() : QString::fromStdString(item->print(&exif));
        };
        auto add = [&lines](const QString &label, const QString &text) {
            if (!text.trimmed().isEmpty())
                lines << label + "  " + text.trimmed();
        };
        add("Camera", value("Exif.Image.Make") + " " + value("Exif.Image.Model"));
        add("Lens", value("Exif.Photo.LensModel"));
        add("ISO", value("Exif.Photo.ISOSpeedRatings"));
        add("Aperture", value("Exif.Photo.FNumber"));
        add("Shutter", value("Exif.Photo.ExposureTime"));
        const auto latitude = value("Exif.GPSInfo.GPSLatitude");
        const auto longitude = value("Exif.GPSInfo.GPSLongitude");
        if (!latitude.isEmpty() && !longitude.isEmpty()) {
            add("GPS", latitude + " " + value("Exif.GPSInfo.GPSLatitudeRef") + ", " +
                       longitude + " " + value("Exif.GPSInfo.GPSLongitudeRef"));
        }
    } catch (const Exiv2::Error &) {
        // Basic file information remains useful even with malformed or missing EXIF.
    }
    return lines.join('\n');
}

} // namespace Imaging
