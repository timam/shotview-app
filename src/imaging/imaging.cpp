#include "imaging.h"
#include "gopro.h"
#include "photoinfo.h"

#include <QBuffer>
#include <QColorSpace>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QLocale>
#include <QTransform>

#include <libraw/libraw.h>
#ifndef Q_OS_MACOS
#include <libheif/heif_cxx.h>
#include <exiv2/exiv2.hpp>
#endif

#include <memory>

namespace Imaging {
#ifdef Q_OS_WIN
QImage decodeWic(const QString &path);
#elif defined(Q_OS_MACOS)
QImage decodeImageIO(const QString &path, QSize bounds, QSize *originalSize, bool stored = false);
QImage decodeCoreImage(const QString &path, QSize bounds, QSize *originalSize, bool hdr);
PhotoInfo readImageIO(const QString &path);
#endif

namespace {

const QStringList rawTypes{"arw", "cr2", "cr3", "dng", "nef", "nrw", "orf", "pef", "raf", "raw",
                           "rw2", "sr2", "srw", "3fr", "erf", "iiq", "kdc", "mos", "mrw", "x3f",
                           "crw", "dcr", "fff", "mdc", "ori", "rwl", "srf", "sti", "gpr"};
const QStringList heifTypes{"avif", "heic", "heif", "hif"};
#ifdef Q_OS_MACOS
const QStringList imageIOTypes{"jxl", "exr", "hdr", "jp2"};
const QStringList jpegTypes{"jpg", "jpeg", "jpe", "jfif"};
#endif

void fail(QString *error, const QString &message)
{
    if (error)
        *error = message;
}

std::unique_ptr<LibRaw> openRaw(const QString &path)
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
    if (qint64(sizes.raw_width) * sizes.raw_height > 128'000'000)
        return {};
    return raw;
}

int previewIndex(const libraw_thumbnail_list_t &list, QSize bounds)
{
    // Prefer a screen preview over both the tiny EXIF thumbnail and the full-size JPEG.
    const int target = qMin(1280, qMax(bounds.width(), bounds.height()));
    int best = -1;
    int edge = 0;
    for (int i = 0; i < qMin(list.thumbcount, LIBRAW_THUMBNAIL_MAXCOUNT); ++i) {
        const auto &item = list.thumblist[i];
        if ((item.tformat != LIBRAW_INTERNAL_THUMBNAIL_JPEG
             && item.tformat != LIBRAW_INTERNAL_THUMBNAIL_PPM
             && item.tformat != LIBRAW_INTERNAL_THUMBNAIL_X3F)
            || item.tlength > 32 * 1024 * 1024
            || qint64(item.twidth) * item.theight > 128'000'000)
            continue;
        const int length = qMax(item.twidth, item.theight);
        if (best < 0 || (edge < target ? length > edge : length >= target && length < edge)) {
            best = i;
            edge = length;
        }
    }
    return best;
}

QImage readPreview(const libraw_thumbnail_t &thumb, QSize bounds)
{
    if (!thumb.thumb || !thumb.tlength)
        return {};
    if (thumb.tformat == LIBRAW_THUMBNAIL_BITMAP && thumb.tcolors == 3
        && qint64(thumb.twidth) * thumb.theight * 3 == thumb.tlength) {
        const QImage rgb(reinterpret_cast<const uchar *>(thumb.thumb), thumb.twidth, thumb.theight,
                         3 * thumb.twidth, QImage::Format_RGB888);
        if (rgb.width() > bounds.width() || rgb.height() > bounds.height())
            return rgb.scaled(bounds, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        return rgb.copy();
    }
    if (thumb.tformat != LIBRAW_THUMBNAIL_JPEG)
        return {};
    auto bytes = QByteArray::fromRawData(thumb.thumb, thumb.tlength);
    QBuffer buffer(&bytes);
    if (!buffer.open(QIODevice::ReadOnly))
        return {};
    QImageReader reader(&buffer, "jpeg");
    const auto size = reader.size();
    if (size.isEmpty() || qint64(size.width()) * size.height() > 128'000'000)
        return {};
    if (size.width() > bounds.width() || size.height() > bounds.height())
        reader.setScaledSize(size.scaled(bounds, Qt::KeepAspectRatio));
    return reader.read();
}

QImage develop(const QString &path, QSize bounds, QSize *originalSize)
{
    QByteArray dng;
    auto raw = openRaw(path);
    if (!raw)
        return {};
    if (path.endsWith(".gpr", Qt::CaseInsensitive)) {
        const auto &sizes = raw->imgdata.sizes;
        dng = decodeGoPro(path, {sizes.raw_width, sizes.raw_height}, GoProOutput::UncompressedDng);
        if (dng.isEmpty() || raw->open_buffer(dng.data(), dng.size()))
            return {};
        raw->imgdata.params.use_camera_wb = 1;
    }
    const auto &sizes = raw->imgdata.sizes;
    QSize original(sizes.width, sizes.height);
    if (sizes.flip & 4)
        original.transpose();
    // A Bayer block already contains all three colors. Skip full demosaicing
    // only when one output pixel per block still covers the requested view.
    const bool half = !bounds.isEmpty() && raw->imgdata.idata.filters > 1000
        && !raw->is_fuji_rotated() && sizes.pixel_aspect == 1.0
        && (original.width() >= 2LL * bounds.width() || original.height() >= 2LL * bounds.height());
    raw->imgdata.params.half_size = half;
    if (raw->unpack() || raw->dcraw_process())
        return {};
    int width = 0, height = 0, channels = 0, bits = 0;
    raw->get_mem_image_format(&width, &height, &channels, &bits);
    if (bits != 8 || channels != 3 || qint64(width) * height > 128'000'000)
        return {};
    QImage result(width, height, QImage::Format_RGB888);
    if (result.isNull() || raw->copy_mem_image(result.bits(), result.bytesPerLine(), 0))
        return {};
    if (half) {
        if (originalSize)
            *originalSize = original;
        // Odd sensor dimensions round up in half-size mode. Fit the original aspect ratio.
        return result.scaled(original.scaled(bounds, Qt::KeepAspectRatio),
                             Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    }
    return result;
}

#ifndef Q_OS_MACOS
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
#endif

PhotoInfo readPhotoInfo(const QString &path)
{
    PhotoInfo info;
#ifdef Q_OS_MACOS
    info = readImageIO(path);
    // Image I/O does not recognize a few older RAW containers.
    if (!info.camera.trimmed().isEmpty() || !Imaging::isRaw(path))
        return info;
    if (const auto raw = openRaw(path)) {
        const auto &id = raw->imgdata.idata;
        const auto &shot = raw->imgdata.other;
        info.camera = cameraText(id.make, id.model);
        if (info.taken.isEmpty() && shot.timestamp > 0)
            info.taken = dateText(QDateTime::fromSecsSinceEpoch(shot.timestamp));
        if (shot.iso_speed > 0)
            info.iso = QString::number(qRound(shot.iso_speed));
        if (shot.aperture > 0)
            info.aperture = apertureText(shot.aperture);
        if (shot.shutter > 0)
            info.shutter = shutterText(shot.shutter);
    }
#else
    try {
        // Decoder diagnostics can include private filenames and metadata.
        static const bool quiet = [] {
            Exiv2::LogMsg::setLevel(Exiv2::LogMsg::mute);
            return true;
        }();
        Q_UNUSED(quiet)
        auto photo = Exiv2::ImageFactory::open(std::make_unique<Exiv2::FileIo>(path.toStdString()));
        // Exiv2 returns null for some formats that the image decoder can display.
        if (!photo)
            return info;
        photo->readMetadata();
        const auto &exif = photo->exifData();
        auto value = [&exif](const char *key) {
            const auto item = exif.findKey(Exiv2::ExifKey(key));
            return item == exif.end() ? QString() : QString::fromStdString(item->print(&exif));
        };
        info.camera = cameraText(value("Exif.Image.Make"), value("Exif.Image.Model"));
        info.lens = value("Exif.Photo.LensModel");
        info.taken = exifDateText(value("Exif.Photo.DateTimeOriginal"));
        info.iso = value("Exif.Photo.ISOSpeedRatings");
        info.aperture = value("Exif.Photo.FNumber");
        info.shutter = value("Exif.Photo.ExposureTime");
        const auto latitude = value("Exif.GPSInfo.GPSLatitude");
        const auto longitude = value("Exif.GPSInfo.GPSLongitude");
        if (!latitude.isEmpty() && !longitude.isEmpty()) {
            info.gps = latitude + " " + value("Exif.GPSInfo.GPSLatitudeRef") + ", " +
                       longitude + " " + value("Exif.GPSInfo.GPSLongitudeRef");
        }
    } catch (const Exiv2::Error &) {
        // Basic file information remains useful even with malformed or missing EXIF.
    }
#endif
    return info;
}

} // namespace

QStringList extensions()
{
    auto formats = QStringList{"jpg", "jpeg", "jpe", "jfif", "png", "apng", "bmp", "gif",
                               "webp", "tif", "tiff"} + heifTypes + rawTypes;
#ifdef Q_OS_MACOS
    formats += imageIOTypes;
#endif
    return formats;
}

bool isRaw(const QString &path)
{
    return rawTypes.contains(QFileInfo(path).suffix().toLower());
}

QImage rawPreview(const QString &path, QSize bounds, QSize *originalSize)
{
    auto raw = openRaw(path);
    if (!raw || bounds.isEmpty())
        return {};
    const auto &sizes = raw->imgdata.sizes;
    QSize original(sizes.width, sizes.height);
    if (sizes.flip & 4)
        original.transpose();

    int flip = sizes.flip;
    QImage image;
    if (path.endsWith(".gpr", Qt::CaseInsensitive)) {
        const QSize sensor(sizes.raw_width, sizes.raw_height);
        const auto rgb = decodeGoPro(path, sensor, GoProOutput::PreviewRgb);
        const QSize size(sensor.width() / 4, sensor.height() / 4);
        if (size.isEmpty() || rgb.size() != qint64(size.width()) * size.height() * 3)
            return {};
        image = QImage(reinterpret_cast<const uchar *>(rgb.constData()), size.width(), size.height(),
                       3 * size.width(), QImage::Format_RGB888).copy();
        // The SDK's RGB preview reverses columns before applying EXIF orientation.
        flip ^= 1;
        if (flip & 4)
            bounds.transpose();
        if (image.width() > bounds.width() || image.height() > bounds.height())
            image = image.scaled(bounds, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    } else {
        const auto &list = raw->imgdata.thumbs_list;
        const int best = previewIndex(list, bounds);
        if (best < 0 || raw->unpack_thumb_ex(best))
            return {};
        if (list.thumblist[best].tflip <= 7)
            flip = list.thumblist[best].tflip;
        if (flip & 4)
            bounds.transpose();
        image = readPreview(raw->imgdata.thumbnail, bounds);
    }
    if (image.isNull())
        return {};
    // LibRaw applies horizontal and vertical flips before swapping axes.
    const int x = flip & 1 ? -1 : 1;
    const int y = flip & 2 ? -1 : 1;
    if (flip & 4)
        image = image.transformed(QTransform(0, x, y, 0, 0, 0));
    else if (flip & 3)
        image = image.transformed(QTransform::fromScale(x, y));
    if (!image.colorSpace().isValid())
        image.setColorSpace(QColorSpace::SRgb);
    if (originalSize)
        *originalSize = original;
    return image;
}

QImage storedThumbnail(const QString &path)
{
    constexpr QSize bounds(160, 160);
    QSize original;
    QImage image;
    if (isRaw(path))
        image = rawPreview(path, bounds, &original);
#ifdef Q_OS_MACOS
    else
        image = decodeImageIO(path, bounds, &original, true);
#endif
    if (image.isNull() || original.isEmpty())
        return {};
    // Cameras fit the photo into a 4:3 thumbnail with black bars.
    QRect photo({}, original.scaled(image.size(), Qt::KeepAspectRatio));
    photo.moveCenter(image.rect().center());
    return image.copy(photo);
}

bool isHdr(const QImage &image)
{
    return image.format() == QImage::Format_RGBA16FPx4_Premultiplied;
}

QImage load(const QString &path, QSize maxSize, QString *error, QSize *originalSize, bool hdr)
{
    if (error)
        error->clear();
    if (originalSize)
        *originalSize = {};
    const auto type = QFileInfo(path).suffix().toLower();
    QImage image;
#ifdef Q_OS_MACOS
    // The other formats load no faster this way.
    if (jpegTypes.contains(type) || heifTypes.contains(type)) {
        image = decodeCoreImage(path, maxSize, originalSize, hdr);
        if (!image.isNull())
            return image;
    }
#else
    Q_UNUSED(hdr) // shortcut: HDR shows on macOS only, until the Windows decoders and window support it
#endif
    if (rawTypes.contains(type)) {
        image = develop(path, maxSize, originalSize);
        if (image.isNull())
            fail(error, "Cannot develop this RAW photo. Check the file and LibRaw camera support.");
#ifdef Q_OS_MACOS
    } else if (imageIOTypes.contains(type)) {
        image = decodeImageIO(path, maxSize, originalSize);
        if (image.isNull())
            fail(error, "macOS could not decode this photo. Check the format and image size.");
#endif
    } else if (heifTypes.contains(type)) {
#ifdef Q_OS_MACOS
        image = decodeImageIO(path, maxSize, originalSize);
#else
        image = decodeHeif(path);
#ifdef Q_OS_WIN
        if (image.isNull())
            image = decodeWic(path);
#endif
        if (image.isNull()) {
            QImageReader reader(path);
            reader.setAutoTransform(true);
            image = reader.read();
        }
#endif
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
    const auto info = readPhotoInfo(path);
    QStringList lines{file.fileName()};
    auto add = [&lines](const QString &label, const QString &text) {
        if (!text.trimmed().isEmpty())
            lines << label + "  " + text.trimmed();
    };
    if (info.taken.isEmpty())
        add("Modified", dateText(file.lastModified()));
    else
        add("Taken", info.taken);
    if (!size.isEmpty())
        add("Pixels", QString("%1 × %2").arg(size.width()).arg(size.height()));
    if (file.exists())
        add("Size", QLocale().formattedDataSize(file.size(), 1, QLocale::DataSizeSIFormat));
    add("Camera", info.camera);
    add("Lens", info.lens);
    add("Shutter", info.shutter);
    add("Aperture", info.aperture);
    add("ISO", info.iso);
    add("GPS", info.gps);
    return lines.join('\n');
}

} // namespace Imaging
