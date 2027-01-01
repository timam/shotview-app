#include "imaging.h"
#include "gopro.h"
#include "photoinfo.h"

#include <QBuffer>
#include <QColorSpace>
#include <QDataStream>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QLocale>
#include <QRegularExpression>
#include <QTransform>

#include <libraw/libraw.h>
#ifndef Q_OS_MACOS
#include <libheif/heif_cxx.h>
#include <exiv2/exiv2.hpp>
#endif

#include <memory>
#include <tuple>

namespace Imaging {
#ifdef Q_OS_WIN
QImage decodeWic(const QString &path);
#elif defined(Q_OS_MACOS)
QImage decodeImageIO(const QString &path, QSize bounds, QSize *originalSize, bool stored = false);
QImage decodeCoreImage(const QString &path, QSize bounds, QSize *originalSize, bool hdr);
QImage decodeCoreImage(const QByteArray &jpeg, QSize bounds);
QImage developCoreImage(const QString &path, QSize bounds, QSize *originalSize);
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

// Qt refuses pictures over 256 MB. Allow the 128 megapixels ShotView does, at 4 bytes each.
[[maybe_unused]] const bool roomForLargePhotos = [] {
    QImageReader::setAllocationLimit(512);
    return true;
}();

void fail(QString *error, const QString &message)
{
    if (error)
        *error = message;
}

// QImageReader reads the file while holding a lock that every other one needs, even for an icon.
// Wait here for a photo that is still downloading from iCloud, so that the window doesn't freeze.
void waitForFile(const QString &path)
{
    QFile file(path);
    if (file.open(QFile::ReadOnly))
        file.peek(1);
}

std::unique_ptr<LibRaw> openRaw(const QString &path)
{
    // The decoder exceeds the stack available to some Qt worker threads.
    auto raw = std::make_unique<LibRaw>();
    raw->imgdata.params.output_color = 1; // sRGB
    raw->imgdata.params.use_camera_wb = 1;
    // Without one, LibRaw would guess from the average color, which takes the red out of a sunset.
    raw->imgdata.rawparams.options |= LIBRAW_RAWOPTIONS_CAMERAWB_FALLBACK_TO_DAYLIGHT;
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

QSize photoSize(const LibRaw &raw)
{
    const auto &sizes = raw.imgdata.sizes;
    const QSize size(sizes.width, sizes.height);
    return sizes.flip & 4 ? size.transposed() : size;
}

// What the camera calls the photo's size. The decoders keep some pixels of border.
QSize cameraSize(const LibRaw &raw, QSize written)
{
    const auto whole = photoSize(raw);
    const auto &sizes = raw.imgdata.sizes;
    // LibRaw starts this area at a whole block of the color pattern, which can cut up to 5 pixels off.
    // An odd length shows it, and the cameras' own are multiples of 8.
    const auto length = [](int cut) { return cut % 2 ? (cut + 7) / 8 * 8 : cut; };
    QSize inner(length(sizes.raw_inset_crops[0].cwidth), length(sizes.raw_inset_crops[0].cheight));
    if (sizes.flip & 4)
        inner.transpose();
    // Either can also be a preview's or another shape's.
    for (const auto size : {written, inner}) {
        if (covers(size, whole, whole))
            return size;
    }
    return whole;
}

// Empty when the header is unreadable or claims too many pixels.
QSize jpegSize(const libraw_thumbnail_t &thumb)
{
    if (!thumb.thumb || thumb.tformat != LIBRAW_THUMBNAIL_JPEG)
        return {};
    auto bytes = QByteArray::fromRawData(thumb.thumb, thumb.tlength);
    QBuffer buffer(&bytes);
    if (!buffer.open(QIODevice::ReadOnly))
        return {};
    const auto size = QImageReader(&buffer, "jpeg").size();
    return qint64(size.width()) * size.height() > 128'000'000 ? QSize() : size;
}

// False when the JPEG breaks off, which the decoders would show as a gray area.
// shortcut: a few bad bytes in the middle go unnoticed, until a decoder reports them.
bool hasEnd(const libraw_thumbnail_t &thumb)
{
    const QByteArrayView bytes(thumb.thumb, thumb.tlength);
    const auto end = bytes.lastIndexOf("\xff\xd9"); // Some cameras add padding after it.
    // A thumbnail in the JPEG's EXIF has an end of its own, but the picture's scan follows that.
    return end >= 0 && !bytes.sliced(end).contains("\xff\xda");
}

int previewFlip(const LibRaw &raw, int index)
{
    const auto &item = raw.imgdata.thumbs_list.thumblist[index];
    const auto &sizes = raw.imgdata.sizes;
    // LibRaw also reports 0 for a JPEG without an orientation, as in a Nikon NEF. That one lies like
    // the sensor and turns with the photo, unless its shape shows that it was turned already.
    // A square one, or one stored upright in a photo turned by 180 degrees, can't be told apart.
    const bool turned = sizes.flip & 4
        && (item.twidth < item.theight) != (sizes.width < sizes.height);
    const bool unknown = item.tflip == 0 && item.tformat == LIBRAW_INTERNAL_THUMBNAIL_JPEG && !turned;
    return item.tflip > 7 || unknown ? sizes.flip : item.tflip;
}

// The smallest preview long enough for the view, else the longest.
// With wholePhoto, only one that covers the view counts.
int previewIndex(LibRaw &raw, QSize bounds, QSize original, bool wholePhoto)
{
    const auto &list = raw.imgdata.thumbs_list;
    const int count = qMin(list.thumbcount, LIBRAW_THUMBNAIL_MAXCOUNT);
    int best = -1;
    QSize bestSize;
    const auto consider = [&](int index, QSize size) {
        if (previewFlip(raw, index) & 4)
            size.transpose();
        if (qint64(size.width()) * size.height() > 128'000'000
            || (wholePhoto && !covers(size, bounds, original)))
            return;
        const int edge = qMax(size.width(), size.height());
        const int bestEdge = qMax(bestSize.width(), bestSize.height());
        if (best < 0 || (longEnough(bestSize, bounds, original)
                             ? longEnough(size, bounds, original) && edge < bestEdge
                             : edge > bestEdge)) {
            best = index;
            bestSize = size;
        }
    };
    // LibRaw lists the full-size JPEG of a Canon CR3 without its size. Only the JPEG itself tells,
    // so read that when no other is long enough.
    for (const bool listed : {true, false}) {
        for (int i = 0; i < count; ++i) {
            const auto &item = list.thumblist[i];
            QSize size(item.twidth, item.theight);
            if ((item.tformat != LIBRAW_INTERNAL_THUMBNAIL_JPEG
                 && item.tformat != LIBRAW_INTERNAL_THUMBNAIL_PPM
                 && item.tformat != LIBRAW_INTERNAL_THUMBNAIL_X3F)
                || !item.tlength || item.tlength > 64 * 1024 * 1024 || size.isEmpty() == listed)
                continue;
            if (!listed)
                size = raw.unpack_thumb_ex(i) ? QSize() : jpegSize(raw.imgdata.thumbnail);
            if (!size.isEmpty())
                consider(i, size);
        }
        if (best >= 0 && longEnough(bestSize, bounds, original))
            break;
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
    const auto size = jpegSize(thumb);
    if (size.isEmpty())
        return {};
    auto bytes = QByteArray::fromRawData(thumb.thumb, thumb.tlength);
#ifdef Q_OS_MACOS
    if (const auto image = decodeCoreImage(bytes, bounds); !image.isNull())
        return image;
#endif
    QBuffer buffer(&bytes);
    if (!buffer.open(QIODevice::ReadOnly))
        return {};
    QImageReader reader(&buffer, "jpeg");
    if (size.width() > bounds.width() || size.height() > bounds.height())
        reader.setScaledSize(size.scaled(bounds, Qt::KeepAspectRatio));
    return reader.read();
}

QImage develop(const QString &path, QSize bounds, QSize *originalSize)
{
    QByteArray dng;
    auto raw = openRaw(path);
    const bool goPro = path.endsWith(".gpr", Qt::CaseInsensitive);
#ifdef Q_OS_MACOS
    // Apple can't read GoPro's compression, and draws what is missing from a cut-off file in black.
    // shortcut: only a DNG's first tile or strip is checked, and a hole filled with zeros goes
    // unnoticed. Read the whole tile list if cut-off DNGs turn up. A file LibRaw refuses isn't
    // checked at all, so a cut-off one from a camera only Apple knows could come out black.
    const auto complete = [&] {
        const auto &data = raw->get_internal_data_pointer()->unpacker_data;
        return holdsData(data.data_offset, data.data_size, QFileInfo(path).size());
    };
    if (!goPro && (!raw || complete())) {
        QSize size;
        const auto image = developCoreImage(path, bounds, &size);
        // LibRaw keeps a few more pixels at the edges. The photo has one size, whoever develops it.
        const auto original = raw ? photoSize(*raw) : size;
        if (!image.isNull() && covers(size, original, original)) {
            if (originalSize)
                *originalSize = original;
            return image;
        }
    }
#endif
    if (!raw)
        return {};
    if (goPro) {
        const auto &sizes = raw->imgdata.sizes;
        dng = decodeGoPro(path, {sizes.raw_width, sizes.raw_height}, GoProOutput::UncompressedDng);
        if (dng.isEmpty() || raw->open_buffer(dng.data(), dng.size()))
            return {};
    }
    const auto &sizes = raw->imgdata.sizes;
    const auto original = photoSize(*raw);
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

// With wholePhoto, null unless the file holds a JPEG that covers the view.
QImage readRawPreview(const QString &path, QSize bounds, QSize *originalSize, bool wholePhoto)
{
    auto raw = openRaw(path);
    if (!raw || bounds.isEmpty())
        return {};
    const auto &sizes = raw->imgdata.sizes;
    const auto original = photoSize(*raw);

    int flip = sizes.flip;
    QImage image;
    if (!wholePhoto && path.endsWith(".gpr", Qt::CaseInsensitive)) {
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
        const int best = previewIndex(*raw, bounds, original, wholePhoto);
        if (best < 0 || raw->unpack_thumb_ex(best))
            return {};
        flip = previewFlip(*raw, best);
        auto size = jpegSize(raw->imgdata.thumbnail);
        if (flip & 4)
            size.transpose();
        // The listed size can be wrong.
        if (wholePhoto && (!covers(size, bounds, original) || !hasEnd(raw->imgdata.thumbnail)))
            return {};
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

#ifndef Q_OS_MACOS
// Reads only what the header needs.
struct HeifReader final : heif::Context::Reader
{
    explicit HeifReader(const QString &path) : file(path) {}
    int64_t get_position() const override { return file.pos(); }
    int read(void *data, size_t size) override
    {
        return file.read(static_cast<char *>(data), qint64(size)) == qint64(size) ? 0 : 1;
    }
    int seek(int64_t position) override { return file.seek(position) ? 0 : 1; }
    heif_reader_grow_status wait_for_file_size(int64_t size) override
    {
        return size <= file.size() ? heif_reader_grow_status_size_reached
                                   : heif_reader_grow_status_size_beyond_eof;
    }
    QFile file;
};

QSize heifSize(const QString &path)
{
    HeifReader reader(path);
    if (!reader.file.open(QFile::ReadOnly))
        return {};
    try {
        heif::Context context;
        context.read_from_reader(reader);
        const auto handle = context.get_primary_image_handle();
        return {handle.get_width(), handle.get_height()};
    } catch (const heif::Error &) {
        return {};
    }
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
#endif

#ifdef Q_OS_MACOS
// Image I/O reads a zero denominator as 0 and cuts 181 degrees down to 180, so look at the
// fractions themselves. True when the file writes a latitude or longitude that is not sound.
bool brokenPlace(const QString &path)
{
    QFile file(path);
    if (!file.open(QFile::ReadOnly))
        return false;
    // shortcut: checks TIFF files, and EXIF marked "Exif" in the first MiB, as in JPEG and HEIC. Later
    // EXIF and unmarked EXIF (CR3, JXL, PNG, most WebP) are trusted to Image I/O.
    auto tiff = file.read(1 << 20);
    if (!tiff.startsWith("II") && !tiff.startsWith("MM")) {
        // HEIC also says "Exif" in its table of items, so the marker counts only before a TIFF header.
        const QByteArrayView marker("Exif\0\0", 6), little("II*\0", 4), big("MM\0*", 4);
        qsizetype at = -1;
        QByteArrayView next;
        do {
            at = tiff.indexOf(marker, at + 1);
            if (at < 0)
                return false;
            next = QByteArrayView(tiff).sliced(at + marker.size());
        } while (!next.startsWith(little) && !next.startsWith(big));
        tiff.remove(0, at + marker.size());
    }
    QBuffer buffer(&tiff);
    buffer.open(QIODevice::ReadOnly);
    QDataStream in(&buffer);
    in.setByteOrder(tiff.startsWith("II") ? QDataStream::LittleEndian : QDataStream::BigEndian);
    // The type, count and value of a tag in the directory at the offset, all 0 without one.
    const auto find = [&](quint32 directory, quint16 wanted) {
        quint16 entries = 0, tag = 0, type = 0;
        quint32 count = 0, value = 0;
        if (buffer.seek(directory))
            in >> entries;
        for (; entries; --entries) {
            in >> tag >> type >> count >> value;
            if (tag == wanted)
                return std::tuple(type, count, value);
        }
        return std::tuple(quint16(0), quint32(0), quint32(0));
    };
    quint32 first = 0;
    if (buffer.seek(4))
        in >> first;
    const auto position = std::get<2>(find(first, 0x8825));
    if (!position)
        return false;
    for (const auto [tag, limit] : {std::pair(2, 90), std::pair(4, 180)}) {
        const auto [type, count, offset] = find(position, tag);
        if (!type)
            continue;
        if (type != 5 || count != 3 || !buffer.seek(offset))
            return true;
        double degrees = 0;
        for (const int unit : {1, 60, 3600}) {
            quint32 numerator = 0, denominator = 0; // Both stay 0 past the end.
            in >> numerator >> denominator;
            if (!denominator)
                return true;
            degrees += double(numerator) / denominator / unit;
        }
        if (degrees > limit)
            return true;
    }
    return false;
}
#endif

PhotoInfo readPhotoInfo(const QString &path, const LibRaw *raw)
{
    PhotoInfo info;
#ifdef Q_OS_MACOS
    info = readImageIO(path);
    if (!info.place.isNull() && brokenPlace(path))
        info.place = {};
    // Image I/O does not recognize a few older RAW containers.
    if (raw && info.make.isEmpty() && info.model.isEmpty()) {
        const auto &id = raw->imgdata.idata;
        const auto &shot = raw->imgdata.other;
        // LibRaw tidies these, so they can differ from the camera's own spelling.
        info.make = QString(id.make).trimmed();
        info.model = QString(id.model).trimmed();
        if (info.lens.isEmpty()) {
            const auto &lens = raw->imgdata.lens.Lens;
            info.lens = QString::fromUtf8(lens, qstrnlen(lens, sizeof lens)).trimmed();
        }
        const auto &gps = shot.parsed_gps;
        // Not one that was just found broken.
        if (info.place.isNull() && gps.gpsparsed && !brokenPlace(path)) {
            const auto degrees = [](const float (&angle)[3]) {
                return angle[0] + angle[1] / 60. + angle[2] / 3600.;
            };
            info.place = placeAt(degrees(gps.latitude), QString(QChar(gps.latref)),
                                 degrees(gps.longitude), QString(QChar(gps.longref)));
        }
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
        info.make = value("Exif.Image.Make").trimmed();
        info.model = value("Exif.Image.Model").trimmed();
        info.lens = value("Exif.Photo.LensModel");
        info.taken = exifDateText(value("Exif.Photo.DateTimeOriginal"));
        info.iso = value("Exif.Photo.ISOSpeedRatings");
        info.aperture = value("Exif.Photo.FNumber");
        info.shutter = value("Exif.Photo.ExposureTime");
        info.size = {value("Exif.Photo.PixelXDimension").toInt(), value("Exif.Photo.PixelYDimension").toInt()};
        if (raw && raw->imgdata.sizes.flip & 4)
            info.size.transpose();
        // Degrees, minutes and seconds as fractions. NaN when missing or broken.
        auto degrees = [&exif](const char *key) {
            const auto item = exif.findKey(Exiv2::ExifKey(key));
            if (item == exif.end() || item->typeId() != Exiv2::unsignedRational || item->count() != 3)
                return qQNaN();
            double total = 0;
            for (int i = 0; i < 3; ++i) {
                const auto [numerator, denominator] = item->toRational(i);
                if (numerator < 0 || denominator <= 0)
                    return qQNaN();
                total += double(numerator) / denominator / (i == 0 ? 1 : i == 1 ? 60 : 3600);
            }
            return total;
        };
        info.place = placeAt(degrees("Exif.GPSInfo.GPSLatitude"), value("Exif.GPSInfo.GPSLatitudeRef"),
                             degrees("Exif.GPSInfo.GPSLongitude"), value("Exif.GPSInfo.GPSLongitudeRef"));
    } catch (const Exiv2::Error &) {
        // Basic file information remains useful even with malformed or missing EXIF.
    }
#endif
    return info;
}

// As the photo stands on screen, from its header. Empty when that doesn't tell.
QSize shownSize(const QString &path, const PhotoInfo &info, const LibRaw *raw)
{
    const auto type = QFileInfo(path).suffix().toLower();
    if (raw)
        return cameraSize(*raw, info.size);
#ifdef Q_OS_MACOS
    // The system also knows a few cameras that LibRaw doesn't.
    if (rawTypes.contains(type) || heifTypes.contains(type) || imageIOTypes.contains(type))
        return info.size;
#else
    if (rawTypes.contains(type))
        return {};
    if (heifTypes.contains(type)) {
        if (const auto size = heifSize(path); !size.isEmpty())
            return size;
    }
#endif
    QImageReader reader(path);
    const auto size = reader.size();
    return reader.transformation().testFlag(QImageIOHandler::TransformationRotate90) ? size.transposed() : size;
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
    return readRawPreview(path, bounds, originalSize, false);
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
        if (!maxSize.isEmpty())
            image = readRawPreview(path, maxSize, originalSize, true);
        if (image.isNull())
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
        waitForFile(path);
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

Details details(const QString &path)
{
    const QFileInfo file(path);
    waitForFile(path);
    const auto raw = isRaw(path) ? openRaw(path) : nullptr;
    const auto info = readPhotoInfo(path, raw.get());
    const auto size = shownSize(path, info, raw.get());
    // File names and EXIF may hold line breaks, which would pass for lines of their own here.
    auto oneLine = [](QString text) {
        static const QRegularExpression breaks("[\\n\\v\\f\\r\\x{85}\\x{2028}\\x{2029}]");
        return text.replace(breaks, " ");
    };
    QStringList lines{oneLine(file.fileName())};
    auto add = [&lines, &oneLine](const QString &label, const QString &text) {
        if (!text.trimmed().isEmpty())
            lines << label + "  " + oneLine(text.trimmed());
    };
    if (info.taken.isEmpty())
        add("Modified", dateText(file.lastModified()));
    else
        add("Taken", info.taken);
    if (!size.isEmpty())
        add("Pixels", QString("%1 × %2").arg(size.width()).arg(size.height()));
    if (file.exists())
        add("Size", QLocale().formattedDataSize(file.size(), 1, QLocale::DataSizeSIFormat));
    add("Maker", makerName(info.make));
    add("Camera", info.model);
    add("Lens", info.lens);
    add("Shutter", info.shutter);
    add("Aperture", info.aperture);
    add("ISO", info.iso);
    if (!info.place.isNull()) {
        add("GPS", QString("%1 %2, %3 %4")
                .arg(qAbs(info.place.y()), 0, 'f', 4).arg(info.place.y() < 0 ? "S" : "N")
                .arg(qAbs(info.place.x()), 0, 'f', 4).arg(info.place.x() < 0 ? "W" : "E"));
    }
    return {lines.join('\n'), info.place, oneLine(info.make), oneLine(info.model)};
}

} // namespace Imaging
