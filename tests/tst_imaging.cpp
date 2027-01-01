#include "models/photoprovider.h"
#include "imaging/cameras.h"
#include "imaging/imaging.h"
#include "imaging/photoinfo.h"
#include "models/album.h"
#include "rawfixture.h"

#include <QBuffer>
#include <QColorSpace>
#include <QDataStream>
#include <QDir>
#include <QFile>
#include <QImageReader>
#include <QImageWriter>
#include <QOperatingSystemVersion>
#include <QProcess>
#include <QRegularExpression>
#include <qfloat16.h>
#include <QTemporaryDir>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QTest>
#include <QTransform>
#include <QtConcurrentRun>

#include <algorithm>
#include <utility>
#ifdef Q_OS_UNIX
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

// 128 x 128, all red.
static QByteArray heicPhoto()
{
    return QByteArray::fromBase64(
        "AAAAHGZ0eXBoZWljAAAAAG1pZjFoZWljbWlhZgAAAVVtZXRhAAAAAAAAACFoZGxyAAAAAAAAAABwaWN0"
        "AAAAAAAAAAAAAAAAAAAAACJpbG9jAAAAAERAAAEAAQAAAAABeQABAAAAAAAAACkAAAAjaWluZgAAAAAA"
        "AQAAABVpbmZlAgAAAAABAABodmMxAAAAAA5waXRtAAAAAAABAAAA1WlwcnAAAAC2aXBjbwAAAHdodmND"
        "AQNwAAAAkAAAAAAAHvAA/P34+AAADwNgAAEAGEABDAH//wNwAAADAJAAAAMAAAMAHroCQGEAAQAqQgEB"
        "A3AAAAMAkAAAAwAAAwAeoBAgIFlupJKa5uAhoMCAAAAMgAAAAwCEYgABAAdEAcFysCJAAAAAE2NvbHJu"
        "Y2x4AAEADQAGgAAAABRpc3BlAAAAAAAAAIAAAACAAAAAEHBpeGkAAAAAAwgICAAAABdpcG1hAAAAAAAA"
        "AAEAAQSBAgMEAAAAMW1kYXQAAAAlKAGvE4DmqHDT//4mlH/9OueH6eXS0nm9kO5rs7ZgRS2lAAAPmA==");
}

// Tests switch the graphics chip off and leave the setting as it was.
static auto keepProcessorSetting()
{
    return qScopeGuard([set = qEnvironmentVariableIsSet("SHOTVIEW_PROCESSOR"),
                        value = qgetenv("SHOTVIEW_PROCESSOR")] {
        set ? void(qputenv("SHOTVIEW_PROCESSOR", value)) : void(qunsetenv("SHOTVIEW_PROCESSOR"));
    });
}

class ImagingTest : public QObject
{
    Q_OBJECT

private slots:
    void frameStandsOut()
    {
        const auto frame = [](QColor photo) {
            QImage image(320, 213, QImage::Format_RGB32);
            image.fill(photo);
            return frameColor(image);
        };
        const auto gap = [](QColor a, QColor b) { return std::abs(qGray(a.rgb()) - qGray(b.rgb())); };
        for (const QColor photo : {QColor("#f4f4f2"), QColor("#101113"), QColor("#808080"), QColor("#2aa79b"), QColor("#ffd9a0")}) {
            QVERIFY2(gap(frame(photo), photo) >= 60, qPrintable(photo.name() + ' ' + frame(photo).name()));
            QVERIFY(gap(frame(photo), Qt::black) >= 127); // The backdrop is nearly black.
        }
        // A gray photo gets a gray frame, and a colorful one keeps its hue.
        QCOMPARE(frame(QColor("#808080")).hslSaturation(), 0);
        QVERIFY(std::abs(frame(QColor("#2aa79b")).hslHue() - QColor("#2aa79b").hslHue()) < 10);
    }

    void whiteStandsOutOnCalmPhoto()
    {
        const auto light = [](QColor color) {
            const auto linear = [](float value) {
                return value <= .04045f ? value / 12.92f : std::pow((value + .055f) / 1.055f, 2.4f);
            };
            return .2126f * linear(color.redF()) + .7152f * linear(color.greenF()) + .0722f * linear(color.blueF());
        };
        QImage photo(512, 512, QImage::Format_RGB32);
        for (int i = 0; i < 512 * 512; ++i) // Every color, in steps of four.
            photo.setPixel(i % 512, i / 512, qRgb((i & 63) * 255 / 63, (i >> 6 & 63) * 255 / 63, (i >> 12) * 255 / 63));
        const auto calm = calmPhoto(photo);
        float brightest = 0;
        for (int y = 0; y < 512; ++y) {
            for (int x = 0; x < 512; ++x)
                brightest = std::max(brightest, light(calm.pixelColor(x, y)));
        }
        QVERIFY2(1.05f / (brightest + .05f) >= 4.5f, qPrintable(QString::number(1.05f / (brightest + .05f))));
        QVERIFY(light(calm.pixelColor(511, 511)) > .15f); // White stays much lighter than black.
        QCOMPARE(calm.pixelColor(0, 0), QColor(Qt::black));
    }

    void storedThumbnail()
    {
#ifdef Q_OS_MACOS
        // A 3:2 photo is red. Its camera thumbnail is blue, between black bars.
        QImage photo(1200, 800, QImage::Format_RGB32);
        photo.fill(Qt::red);
        QImage small(160, 120, QImage::Format_RGB32);
        small.fill(Qt::black);
        for (int y = 7; y < 113; ++y)
            for (int x = 0; x < 160; ++x)
                small.setPixelColor(x, y, Qt::blue);
        const auto picture = jpegBytes(small);
        QByteArray exif;
        QDataStream out(&exif, QIODevice::WriteOnly);
        out.writeRawData("Exif\0\0MM\0*", 10);
        out << quint32(8) << quint16(0) << quint32(14); // An empty main directory.
        out << quint16(3) << quint16(0x103) << quint16(3) << quint32(1) << quint16(6) << quint16(0)
            << quint16(0x201) << quint16(4) << quint32(1) << quint32(56)
            << quint16(0x202) << quint16(4) << quint32(1) << quint32(picture.size()) << quint32(0);
        exif += picture;
        QByteArray header("\xff\xe1");
        header += char((exif.size() + 2) >> 8);
        header += char(exif.size() + 2);
        auto bytes = jpegBytes(photo);
        QTemporaryDir folder;
        const auto save = [&](const QString &name) {
            QFile file(folder.filePath(name));
            return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size();
        };
        QVERIFY(save("plain.jpg"));
        QVERIFY(Imaging::storedThumbnail(folder.filePath("plain.jpg")).isNull());
#ifdef Q_OS_MACOS
        // Only a photo that is not on this Mac comes from iCloud.
        QVERIFY(Imaging::cloudThumbnail(folder.filePath("plain.jpg"), {320, 320}).isNull());
#endif
        bytes.insert(2, header + exif);
        QVERIFY(save("camera.jpg"));
        const auto found = Imaging::storedThumbnail(folder.filePath("camera.jpg"));
        QCOMPARE(found.size(), QSize(160, 106));
        for (const int y : {2, 53, 104})
            QVERIFY(found.pixelColor(80, y).blue() > 150);
#endif
    }

    void samplePhotos()
    {
        const QDir dir(SAMPLE_DIR);
        const auto names = dir.entryList({"*.jpg"});
        QCOMPARE(names.size(), 13);
        for (const auto &name : names) {
            QString error;
            const QString path = dir.filePath(name);
            const auto image = Imaging::load(path, {128, 128}, &error);
            QVERIFY2(!image.isNull(), qPrintable(error));
            QVERIFY(image.width() <= 128 && image.height() <= 128);
            QVERIFY(image.colorSpace().isValid());
            QVERIFY(Imaging::details(path).text.contains(name));
        }
    }

#ifdef Q_OS_MACOS
    void radiancePhoto()
    {
        QTemporaryDir dir;
        QFile file(dir.filePath("test.hdr"));
        QVERIFY(file.open(QFile::WriteOnly));
        const QByteArray hdr = QByteArray("#?RADIANCE\nFORMAT=32-bit_rle_rgbe\n\n-Y 2 +X 2\n")
            + QByteArray::fromHex("80000081008000810000808180808081");
        QCOMPARE(file.write(hdr), hdr.size());
        file.close();
        QSize original;
        const auto image = Imaging::load(file.fileName(), {1, 1}, nullptr, &original);
        QCOMPARE(original, QSize(2, 2));
        QCOMPARE(image.size(), QSize(1, 1));
        QVERIFY(image.colorSpace().isValid());
        QVERIFY(Imaging::details(file.fileName()).text.contains("test.hdr"));
    }

    void lightAboveWhite()
    {
        if (QOperatingSystemVersion::current() < QOperatingSystemVersion(QOperatingSystemVersion::MacOS, 15))
            QSKIP("HDR photos need macOS 15");
        if (qEnvironmentVariableIsSet("SHOTVIEW_PROCESSOR"))
            QSKIP("HDR photos need the graphics chip");
        // 32 x 16, drawn by Core Image: gray on the left and, on the right, white with a gain map
        // that makes it six times brighter.
        const QString path = BRIGHT_PHOTO;
        for (const QSize bounds : {QSize(), QSize(16, 16)}) {
            QSize original;
            const auto bright = Imaging::load(path, bounds, nullptr, &original, true);
            QVERIFY(Imaging::isHdr(bright));
            QCOMPARE(original, QSize(32, 16));
            QCOMPARE(bright.size(), bounds.isEmpty() ? QSize(32, 16) : QSize(16, 8));
            const auto light = [&bright](int x) {
                return float(reinterpret_cast<const qfloat16 *>(bright.constScanLine(4))[4 * x + 1]);
            };
            // Six times white eases to three, which Display P3 stores as 1.62.
            QVERIFY2(qAbs(light(bright.width() - 2) - 1.62f) < .06f, qPrintable(QString::number(light(bright.width() - 2))));
            const auto normal = Imaging::load(path, bounds, nullptr);
            QVERIFY(!Imaging::isHdr(normal));
            QCOMPARE(normal.pixelColor(normal.width() - 2, 4), QColor(Qt::white));
            QVERIFY(qAbs(light(1) - normal.pixelColor(1, 4).greenF()) < .02f);
        }
        // A photo without extra light stays small in memory, also on an HDR display.
        const auto plain = QDir(SAMPLE_DIR).filePath(QDir(SAMPLE_DIR).entryList({"*.jpg"}).first());
        QVERIFY(!Imaging::isHdr(Imaging::load(plain, {128, 128}, nullptr, nullptr, true)));
    }

    void withoutGraphicsChip()
    {
        const char *variable = "SHOTVIEW_PROCESSOR";
        const auto restore = keepProcessorSetting();
        QTemporaryDir dir;
        const auto heic = dir.filePath("test.heic");
        QFile file(heic);
        QVERIFY(file.open(QFile::WriteOnly));
        QCOMPARE(file.write(heicPhoto()), heicPhoto().size());
        file.close();
        const QDir samples(SAMPLE_DIR);
        for (const auto &path : {samples.filePath(samples.entryList({"*.jpg"}).value(0)), heic}) {
            qunsetenv(variable);
            const auto chip = Imaging::load(path, {}, nullptr).convertedToColorSpace(QColorSpace::SRgb);
            qputenv(variable, "1");
            const auto processor = Imaging::load(path, {}, nullptr)
                                       .convertedToColorSpace(QColorSpace::SRgb);
            QVERIFY(!chip.isNull() && !processor.isNull());
            QCOMPARE(processor.size(), chip.size());
            qint64 difference = 0;
            for (int y = 0; y < chip.height(); ++y) {
                for (int x = 0; x < chip.width(); ++x) {
                    const QRgb a = chip.pixel(x, y), b = processor.pixel(x, y);
                    difference += std::abs(qRed(a) - qRed(b)) + std::abs(qGreen(a) - qGreen(b))
                        + std::abs(qBlue(a) - qBlue(b));
                }
            }
            const double mean = double(difference) / (3.0 * chip.width() * chip.height());
            QVERIFY2(mean < 2, qPrintable(path + ' ' + QString::number(mean)));
        }
        QVERIFY(!Imaging::isHdr(Imaging::load(BRIGHT_PHOTO, {}, nullptr, nullptr, true)));
    }
#endif

    void colorAndScale()
    {
        QTemporaryDir dir;
        const auto path = dir.filePath("photo.png");
        QImage image(40, 20, QImage::Format_RGB32);
        image.fill(Qt::red);
        image.setColorSpace(QColorSpace::DisplayP3);
        QVERIFY(image.save(path));
        const auto loaded = Imaging::load(path, {80, 60}, nullptr);
        QCOMPARE(loaded.size(), image.size());
        QCOMPARE(loaded.colorSpace(), image.colorSpace());
        QCOMPARE(Imaging::load(path, {24, 24}, nullptr).size(), QSize(24, 12));
    }

    void bitmapAndTiff()
    {
        QTemporaryDir dir;
        QImage image(40, 20, QImage::Format_RGB32);
        image.fill(Qt::red);
        for (const auto &suffix : {"bmp", "tiff"}) {
            if (!QImageWriter::supportedImageFormats().contains(suffix))
                QFAIL("Image plugin unavailable");
            const auto path = dir.filePath(QString("test.") + suffix);
            QVERIFY(image.save(path));
            const auto decoded = Imaging::load(path, {}, nullptr);
            QCOMPARE(decoded.size(), image.size());
            QCOMPARE(decoded.pixelColor(0, 0), QColor(Qt::red));
        }
    }

    void heif_data()
    {
        QTest::addColumn<QString>("suffix");
        QTest::addColumn<QByteArray>("bytes");
        // Solid red RGB test patterns encoded with heif-enc.
        QTest::newRow("avif") << QString("avif") << QByteArray::fromBase64(
            "AAAAHGZ0eXBhdmlmAAAAAG1pZjFhdmlmbWlhZgAAAOptZXRhAAAAAAAAACFoZGxyAAAAAAAAAABwaWN0"
            "AAAAAAAAAAAAAAAAAAAAACJpbG9jAAAAAERAAAEAAQAAAAABDgABAAAAAAAAACkAAAAjaWluZgAAAAAA"
            "AQAAABVpbmZlAgAAAAABAABhdjAxAAAAAA5waXRtAAAAAAABAAAAamlwcnAAAABLaXBjbwAAAAxhdjFD"
            "gQAMAAAAABNjb2xybmNseAABAA0ABoAAAAAUaXNwZQAAAAAAAAAgAAAAGAAAABBwaXhpAAAAAAMICAgA"
            "AAAXaXBtYQAAAAAAAAABAAEEgQIDBAAAADFtZGF0EgAKCRgRP3aICGg0IDIaGUeHhiGHnnnmgAAAizy9"
            "aoPNStwI9GqGgYg=");
        QTest::newRow("heic") << QString("heic") << heicPhoto();
    }

    void heif()
    {
        QFETCH(QString, suffix);
        QFETCH(QByteArray, bytes);
        QTemporaryDir dir;
        const auto path = dir.filePath("test." + suffix);
        QFile file(path);
        QVERIFY(file.open(QFile::WriteOnly));
        QCOMPARE(file.write(bytes), bytes.size());
        file.close();
        QString error;
        const auto photo = Imaging::load(path, {}, &error);
        if (photo.isNull()) {
            QVERIFY(error.contains("HEIF/AVIF"));
            QFAIL("HEIF/AVIF codec unavailable");
        }
        QCOMPARE(photo.size(), suffix == "heic" ? QSize(128, 128) : QSize(32, 24));
        // Decoders may return a wider color space, where the same red has smaller numbers.
        const auto red = photo.convertedToColorSpace(QColorSpace::SRgb).pixelColor(0, 0);
        QVERIFY2(red.red() > 240 && red.green() < 15 && red.blue() < 15, qPrintable(red.name()));
    }

    void metadata()
    {
        QTemporaryDir dir;
        const auto path = dir.filePath("camera.jpg");
        QImage image(4, 4, QImage::Format_RGB32);
        image.fill(Qt::green);
        QVERIFY(image.save(path));
        QFile file(path);
        QVERIFY(file.open(QFile::ReadWrite));
        auto jpeg = file.readAll();
        // TIFF IFD0 with one inline ASCII camera make.
        jpeg.insert(2, QByteArray::fromHex(
            "ffe100224578696600004d4d002a000000080001010f0002000000045154360000000000"));
        QVERIFY(file.seek(0));
        QCOMPARE(file.write(jpeg), jpeg.size());
        file.close();
        const auto info = Imaging::details(path);
        const auto details = info.text;
        QCOMPARE(info.make, "QT6");
        QVERIFY(details.contains("Maker  QT6") && !details.contains("Camera  "));
        // Without a date from the camera, the file's own date stands in.
        QVERIFY(details.contains("Modified  ") && !details.contains("Taken  "));
        QCOMPARE(Imaging::exifDateText("0000:00:00 00:00:00"), QString());
        QVERIFY(Imaging::exifDateText("2026:08:24 19:42:05").startsWith("24 "));
    }

    void pixels_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<QByteArray>("bytes");
        QTest::addColumn<QSize>("size");
        // A raw photo behind a small picture, as in most raw files, from a camera held upright.
        const auto raw = [](QSize crop, QSize size = {512, 256}) {
            auto bytes = grayDng(size, 6, crop);
            const auto number = [](quint32 value) {
                QByteArray four(4, '\0');
                qToLittleEndian(value, four.data());
                return four;
            };
            const auto first = quint32(bytes.size());
            bytes += tiffDirectory({{254, 4, 1, number(1)}, {256, 4, 1, number(32)}, {257, 4, 1, number(16)},
                                    {258, 3, 1, number(8)}, {259, 3, 1, number(1)}, {262, 3, 1, number(1)},
                                    {273, 4, 1, number(512)}, {274, 3, 1, number(6)}, {277, 3, 1, number(1)},
                                    {278, 4, 1, number(16)}, {279, 4, 1, number(512)}, {330, 4, 1, number(8)},
                                    {50706, 1, 4, number(0x401)}},
                                   first, QDataStream::LittleEndian);
            qToLittleEndian(first, bytes.data() + 4);
            return bytes;
        };
        QTest::newRow("raw") << "a.dng" << raw({}) << QSize(256, 512);
        // Without the border that only the decoders keep.
        QTest::newRow("raw with a border") << "a.dng" << raw({504, 252}) << QSize(252, 504);
        // Apple doesn't read one this small, so LibRaw's crop stands, as odd as it is.
        auto odd = grayDng({240, 120}, 6, {235, 117});
        const auto name = odd.indexOf(QByteArray::fromHex("14c60200")); // Makes room for DefaultCropOrigin.
        for (int at = name; const quint32 value : {50719u | 4 << 16, 2u, 488u}) {
            qToLittleEndian(value, odd.data() + at);
            at += 4;
        }
        qToLittleEndian(quint64(0), odd.data() + 488);
        QTest::newRow("odd border") << "a.dng" << odd << QSize(117, 235);
        // The sensor's data and directory are gone, and the small picture isn't the photo.
        auto cut = raw({}, {240, 120});
        const auto first = qFromLittleEndian<quint32>(cut.constData() + 4);
        qToLittleEndian(quint32(cut.size() + 1000), cut.data() + first + 2 + 12 * 11 + 8);
        QTest::newRow("cut-off raw") << "a.nef" << cut << QSize();
        auto jpeg = plainJpeg({48, 32}, Qt::red);
        jpeg.insert(2, QByteArray::fromHex("ffe1002245786966000049492a0008000000"
                                           "0100120103000100000006000000" "00000000"));
        QTest::newRow("upright jpeg") << "a.jpg" << jpeg << QSize(32, 48);
        QTest::newRow("small heic") << "a.heic" << heicPhoto() << QSize(128, 128);
#ifdef Q_OS_MACOS
        // Converted below.
        for (const auto *type : {"heic", "tiff", "avif", "exr"})
            QTest::newRow(type) << QString("a.") + type << jpeg << QSize();
#endif
    }

    void pixels()
    {
        QFETCH(QString, name);
        QFETCH(QByteArray, bytes);
        QFETCH(QSize, size);
        QTemporaryDir dir;
        const auto path = dir.filePath(name);
        const bool convert = bytes.startsWith("\xff\xd8") && !name.endsWith(".jpg");
        QFile file(convert ? dir.filePath("source.jpg") : path);
        QVERIFY(file.open(QFile::WriteOnly));
        QCOMPARE(file.write(bytes), bytes.size());
        file.close();
        if (convert) {
            const auto type = QString(QTest::currentDataTag()).replace("exr", "com.ilm.openexr-image");
            QCOMPARE(QProcess::execute("/usr/bin/sips", {"-s", "format", type, file.fileName(), "--out", path}), 0);
            QVERIFY(!Imaging::load(path, {20, 20}, nullptr, &size).isNull()); // As it stands on screen.
            QVERIFY(!size.isEmpty());
        }
        const auto line = Imaging::details(path).text.split('\n').filter("Pixels  ").join("");
        QCOMPARE(line, size.isEmpty() ? QString() : QString("Pixels  %1 × %2").arg(size.width()).arg(size.height()));
    }

    void detailsKeepTheirLines()
    {
        QTemporaryDir dir;
#ifdef Q_OS_WIN
        const QString name = "plain.jpg"; // Windows has no line breaks in names.
#else
        const QString name = "evil\nCamera  Leica\rM11\u2028x.jpg";
#endif
        QFile file(dir.filePath(name));
        QVERIFY(file.open(QFile::WriteOnly));
        QVERIFY(file.write(exifJpeg({}, "", {}, "", "Canon\nLens  Made up", "Canon EOS R5\nGPS  1.0000 N, 1.0000 E")) > 0);
        file.close();
        const auto details = Imaging::details(file.fileName());
        // No value of the file can add a line that looks like another one.
        const auto lines = details.text.split('\n');
        QCOMPARE(lines.first(), QString(name).replace(QRegularExpression("[\\n\\r\\x{2028}]"), " "));
        QCOMPARE(lines.filter(QRegularExpression("^Camera  ")).size(), 1);
        QVERIFY2(lines.filter(QRegularExpression("^(Lens|GPS)  ")).isEmpty(), qPrintable(details.text));
        QVERIFY(!details.make.contains('\n') && !details.model.contains('\n'));
    }

    void placeFromFile_data()
    {
        QTest::addColumn<GpsAngle>("latitude");
        QTest::addColumn<QByteArray>("latitudeRef");
        QTest::addColumn<GpsAngle>("longitude");
        QTest::addColumn<QByteArray>("longitudeRef");
        QTest::addColumn<QPointF>("place");
        QTest::addColumn<QString>("line");
        const GpsAngle north{{57, 1}, {37, 1}, {4152, 100}}, west{{6, 1}, {17, 1}, {258, 10}};
        const GpsAngle none, zero{{0, 1}, {0, 1}, {0, 1}};
        const QByteArray n("N"), s("S"), e("E"), w("W");
        QTest::newRow("north west") << north << n << west << w << QPointF(-6.2905, 57.6282)
                                    << "GPS  57.6282 N, 6.2905 W";
        QTest::newRow("south east") << north << s << west << e << QPointF(6.2905, -57.6282)
                                    << "GPS  57.6282 S, 6.2905 E";
        QTest::newRow("equator") << zero << n << west << w << QPointF(-6.2905, 0)
                                 << "GPS  0.0000 N, 6.2905 W";
        const auto row = [&](const char *name, const GpsAngle &latitude, const GpsAngle &longitude) {
            QTest::newRow(name) << latitude << n << longitude << w << QPointF() << QString();
        };
        QTest::newRow("little-endian") << north << n << west << w << QPointF(-6.2905, 57.6282)
                                       << "GPS  57.6282 N, 6.2905 W";
        row("zeros", zero, zero);
        row("latitude 91", {{91, 1}, {0, 1}, {0, 1}}, west);
        row("longitude 181", north, {{181, 1}, {0, 1}, {0, 1}});
        row("zero denominator", {{57, 1}, {37, 0}, {4152, 100}}, west);
        row("zero over zero", north, {{0, 0}, {0, 0}, {0, 0}});
        row("two parts", {{57, 1}, {37, 1}}, west);
        row("latitude only", north, none);
        row("longitude only", none, west);
    }

    void placeFromFile()
    {
        QFETCH(GpsAngle, latitude);
        QFETCH(QByteArray, latitudeRef);
        QFETCH(GpsAngle, longitude);
        QFETCH(QByteArray, longitudeRef);
        QFETCH(QPointF, place);
        QFETCH(QString, line);
        QTemporaryDir dir;
        QFile file(dir.filePath("place.jpg"));
        QVERIFY(file.open(QFile::WriteOnly));
        const auto order = QByteArrayView(QTest::currentDataTag()) == "little-endian"
            ? QDataStream::LittleEndian : QDataStream::BigEndian;
        const auto jpeg = exifJpeg(latitude, latitudeRef.constData(), longitude,
                                   longitudeRef.constData(), "NIKON CORPORATION ", "NIKON Z 6  ", order);
        QCOMPARE(file.write(jpeg), jpeg.size());
        file.close();
        const auto details = Imaging::details(file.fileName());
        QCOMPARE(details.make, "NIKON CORPORATION");
        QCOMPARE(details.model, "NIKON Z 6");
        QVERIFY2(details.text.contains("\nMaker  Nikon\nCamera  NIKON Z 6"), qPrintable(details.text));
        if (line.isEmpty()) {
            QVERIFY2(details.place.isNull() && !details.text.contains("GPS"), qPrintable(details.text));
            return;
        }
        QVERIFY2(qAbs(details.place.x() - place.x()) < 0.0001 && qAbs(details.place.y() - place.y()) < 0.0001,
                 qPrintable(details.text));
        QVERIFY2(details.text.endsWith(line), qPrintable(details.text));
    }

#ifdef Q_OS_MACOS
    // HEIC names its EXIF in a table of items, well before the EXIF itself.
    void placeInHeic()
    {
        QTemporaryDir dir;
        const auto jpegPath = dir.filePath("place.jpg"), path = dir.filePath("place.heic");
        QFile jpeg(jpegPath);
        QVERIFY(jpeg.open(QFile::WriteOnly));
        QVERIFY(jpeg.write(exifJpeg({{57, 1}, {37, 1}, {0, 1}}, "N", {{6, 1}, {0, 1}, {0, 1}}, "W")) > 0);
        jpeg.close();
        QCOMPARE(QProcess::execute("/usr/bin/sips", {"-s", "format", "heic", jpegPath, "--out", path}), 0);
        QVERIFY(!Imaging::details(path).place.isNull());
        // Converting rewrites a broken fraction, so break the 37 minutes in the HEIC itself.
        QFile file(path);
        QVERIFY(file.open(QFile::ReadWrite));
        auto bytes = file.readAll();
        const auto minutes = bytes.indexOf(QByteArray::fromHex("0000002500000001"));
        QVERIFY(minutes > 0);
        bytes[minutes + 7] = 0;
        QVERIFY(file.seek(0));
        QCOMPARE(file.write(bytes), bytes.size());
        file.close();
        const auto details = Imaging::details(path);
        QVERIFY2(details.place.isNull(), qPrintable(details.text));
    }
#endif

    void drawingsHaveTheirOwnCamera()
    {
        // The file name alone must find each drawing, also those added later.
        int count = 0;
        const QDir root(":/cameras");
        for (const auto &maker : root.entryList(QDir::Dirs))
            for (const auto &file : QDir(root.filePath(maker)).entryList({"*.svg"})) {
                const QString drawing = maker + '/' + file.chopped(4);
                QCOMPARE(Imaging::findCamera(maker, file.chopped(4)).drawing, drawing);
                ++count;
            }
        QVERIFY(count >= 286);

        QFile names(":/cameras/names.tsv");
        QVERIFY(names.open(QIODevice::ReadOnly));
        for (const auto &line : names.readAll().trimmed().split('\n')) {
            const auto row = QString::fromUtf8(line).split('\t');
            QCOMPARE(row.size(), 2);
            QVERIFY2(QFile::exists(":/cameras/" + row[0] + ".svg"), line);
            const auto found = Imaging::findCamera(row[0].section('/', 0, 0), row[1]).drawing;
            // Unless the camera has got a drawing of its own name since.
            const auto letters = [](QString name) { return name.toLower().remove(QRegularExpression("[^a-z0-9]")); };
            QVERIFY2(found == row[0] || letters(found).endsWith(letters(row[1])), qPrintable(line + " found " + found));
        }
    }

    void cameraArt()
    {
        // Every drawing in the folder, also those added later.
        int files = 0, drawn = 0;
        const QDir folder(SAMPLE_DIR "/../../assets/cameras");
        for (const auto &maker : folder.entryList(QDir::Dirs | QDir::NoDotAndDotDot))
            files += QDir(folder.filePath(maker)).entryList({"*.svg"}).size();
        const QDir root(":/cameras");
        for (const auto &maker : root.entryList(QDir::Dirs))
            for (const auto &file : QDir(root.filePath(maker)).entryList({"*.svg"})) {
                const auto art = Imaging::cameraArt(maker + '/' + file.chopped(4));
                QVERIFY2(!art.lines[0].isEmpty() && !art.lines[1].isEmpty() && !art.lines[2].isEmpty(),
                         qPrintable(file));
                QVERIFY2(QRectF(0, 0, 202, 153).contains(art.bounds) && art.bounds.width() > 100,
                         qPrintable(file));
                ++drawn;
            }
        QVERIFY(files > 0);
        QCOMPARE(drawn, files);
        QVERIFY(Imaging::cameraArt("sony/none").bounds.isNull());
        QVERIFY(Imaging::cameraArt({}).lines[0].isEmpty());
        // Stands in for cameras without one, and is no camera's own.
        QVERIFY(Imaging::cameraArt("generic").bounds.width() > 190);
        QVERIFY(Imaging::findCamera("Canon", "generic").drawing.isEmpty());
    }

    void cameraArtShapes_data()
    {
        QTest::addColumn<QByteArray>("shapes");
        QTest::addColumn<QRectF>("bounds"); // Null when nothing may be drawn.
        const auto group = [](const char *shape) {
            return QByteArray("<g stroke-width=\"2\">") + shape + "</g>";
        };
        QTest::newRow("circle") << group("<circle cx=\"50\" cy=\"40\" r=\"10\"/>") << QRectF(40, 30, 20, 20);
        QTest::newRow("empty path")
            << group("<path d=\"\"/><circle cx=\"50\" cy=\"40\" r=\"10\"/>") << QRectF(40, 30, 20, 20);
        QTest::newRow("turned ellipse")
            << group("<ellipse cx=\"50\" cy=\"40\" rx=\"20\" ry=\"5\" transform=\"rotate(90 40 40)\"/>")
            << QRectF(35, 30, 10, 40);
        QTest::newRow("turned circle")
            << group("<circle cx=\"50\" cy=\"40\" r=\"10\" transform=\"rotate(90 40 40)\"/>") << QRectF(30, 40, 20, 20);
        const auto nothing = [&](const char *name, const char *shape) {
            QTest::newRow(name) << group("<path d=\"M1 1 L9 9\"/>") + group(shape) << QRectF();
        };
        nothing("unknown element", "<rect width=\"4\" height=\"4\"/>");
        nothing("unknown transform", "<path d=\"M1 1 L9 9\" transform=\"scale(2)\"/>");
        nothing("relative start", "<path d=\"m1 1 9 9\"/>");
        nothing("not a number", "<circle cx=\"x\" cy=\"40\" r=\"10\"/>");
        QTest::newRow("unknown width") << QByteArray("<g stroke-width=\"3\"><path d=\"M1 1 L9 9\"/></g>")
                                       << QRectF();
        QTest::newRow("outside a group") << QByteArray("<path d=\"M1 1 L9 9\"/>") << QRectF();
        QTest::newRow("cut off") << QByteArray("<g stroke-width=\"2\"><path d=\"M1 1 L9 9\"/>") << QRectF();
    }

    void cameraArtShapes()
    {
        QFETCH(QByteArray, shapes);
        QFETCH(QRectF, bounds);
        QTemporaryDir dir;
        QFile file(dir.filePath("camera.svg"));
        QVERIFY(file.open(QFile::WriteOnly));
        file.write("<svg xmlns=\"http://www.w3.org/2000/svg\">" + shapes + "</svg>");
        file.close();
        const auto art = Imaging::cameraArt("camera", dir.path());
        if (bounds.isNull()) {
            QVERIFY(art.bounds.isNull() && art.lines[0].isEmpty());
            return;
        }
        QVERIFY(!art.lines[0].isEmpty() && art.lines[1].isEmpty() && art.lines[2].isEmpty());
        for (const auto gap : {art.bounds.x() - bounds.x(), art.bounds.y() - bounds.y(),
                               art.bounds.width() - bounds.width(), art.bounds.height() - bounds.height()})
            QVERIFY2(qAbs(gap) < .1, qPrintable(art.lines[0]));
    }

    void findsCamera_data()
    {
        QTest::addColumn<QString>("make");
        QTest::addColumn<QString>("model");
        QTest::addColumn<QString>("drawing");
        QTest::addColumn<QString>("shown");
        const auto row = [](const char *make, const char *model, const char *drawing,
                            const char *shown) {
            QTest::newRow(model) << make << model << drawing << shown;
        };
        row("SONY", "ILCE-7M4", "sony/a7-iv", "Sony|A7 IV");
        row("SONY", "ILCE-7", "sony/alpha-7", "Sony|A7");
        row("SONY", "ILCE-7RM5", "sony/a7r-v", "Sony|A7R V");
        row("SONY", "ILCE-6700", "sony/a6700", "Sony|A6700");
        row("SONY", "DSC-RX100M7", "sony/cyber-shot-dsc-rx100-vii", "Sony|RX100 VII");
        row("SONY", "ZV-E10M2", "sony/zv-e10-ii", "Sony|ZV-E10 II");
        row("SONY", "ILME-FX30", "sony/fx30", "Sony|FX30");
        row("NIKON CORPORATION", "NIKON Z 9", "nikon/z9", "Nikon|Z9");
        row("NIKON CORPORATION", "NIKON Z 6_2", "nikon/z6-ii", "Nikon|Z6 II");
        row("NIKON CORPORATION", "NIKON Z6_3", "nikon/z6-iii", "Nikon|Z6 III");
        row("NIKON CORPORATION", "NIKON Z f", "nikon/zf", "Nikon|Zf");
        row("NIKON CORPORATION", "NIKON Z fc", "nikon/z-fc", "Nikon|Z fc");
        row("NIKON CORPORATION", "NIKON D850", "nikon/d850", "Nikon|D850");
        row("Canon", "Canon EOS R5m2", "canon/eos-r5-mark-ii", "Canon|EOS R5 Mark II");
        row("Canon", "Canon EOS R5", "canon/eos-r5", "Canon|EOS R5");
        row("Canon", "Canon EOS M6 Mark II", "canon/eos-m6-mark-ii", "Canon|EOS M6 Mark II");
        row("Canon", "Canon EOS Kiss X80", "canon/eos-1300d", "Canon|EOS Kiss X80");
        row("FUJIFILM", "X-T30 II", "fujifilm/x-t30-ii", "Fujifilm|X-T30 II");
        row("FUJIFILM", "X100VI", "fujifilm/x100vi", "Fujifilm|X100VI");
        row("Panasonic", "DC-S5M2X", "panasonic/lumix-dc-s5-iix", "Panasonic|S5 IIX");
        row("OLYMPUS CORPORATION", "E-M1MarkIII", "olympus/om-d-e-m1-mark-iii",
            "Olympus|E-M1 Mark III");
        row("OM Digital Solutions", "OM-1MarkII", "olympus/om-system-om-1-mark-ii",
            "OM System|OM-1 Mark II");
        row("RICOH IMAGING COMPANY, LTD.", "PENTAX K-3 Mark III", "pentax/k-3-mark-iii",
            "Pentax|K-3 Mark III");
        row("RICOH IMAGING COMPANY, LTD.", "RICOH GR IIIx", "ricoh/gr-iiix", "Ricoh|GR IIIx");
        row("LEICA CAMERA AG", "LEICA Q3", "leica/q3", "Leica|Q3");
        row("Panasonic", "DC-S9", "panasonic/lumix-s9", "Panasonic|S9");
        // Never a similar camera's drawing.
        row("Panasonic", "DMC-S5", "", "Panasonic|S5");
        row("SONY", "ILCE-QX1", "", "Sony|QX1");
        row("SONY", "ILCA-99M2", "", "Sony|A99 II");
        row("SONY", "ILCE-7M9", "", "Sony|A7 IX");
        row("Canon", "Canon EOS R5 X", "", "Canon|EOS R5 X");
        row("Apple", "iPhone 16 Pro", "", "|iPhone 16 Pro");
        row("SONY", "", "", "|");
    }
    void findsCamera()
    {
        QFETCH(QString, make);
        QFETCH(QString, model);
        const auto camera = Imaging::findCamera(make, model);
        QTEST(camera.drawing, "drawing");
        QTEST(camera.maker + '|' + camera.name, "shown");
    }

    void makerName_data()
    {
        QTest::addColumn<QString>("make");
        QTest::addColumn<QString>("name");
        QTest::newRow("Nikon") << "NIKON CORPORATION" << "Nikon";
        QTest::newRow("Sony") << "SONY" << "Sony";
        QTest::newRow("Olympus") << "OLYMPUS IMAGING CORP." << "Olympus";
        QTest::newRow("Leica") << "LEICA CAMERA AG" << "Leica";
        QTest::newRow("Apple") << "Apple" << "";
        QTest::newRow("unknown") << "Hasselblad" << "Hasselblad";
        QTest::newRow("none") << "" << "";
    }

    void makerName()
    {
        QFETCH(QString, make);
        QFETCH(QString, name);
        QCOMPARE(Imaging::makerName(make), name);
    }

    void rawMetadata()
    {
        const auto info = Imaging::details(QStringLiteral(GPR_SAMPLE_DIR "/HERO7/GOPR9231.GPR"));
        const auto details = info.text;
        QCOMPARE(info.make, "GoPro");
        QVERIFY(!info.model.isEmpty());
        for (auto label : {"Taken  ", "Maker  GoPro", "Camera  ", "ISO  ", "Aperture  ƒ/", "Shutter  1/"})
            QVERIFY2(details.contains(label), qPrintable(details));
    }

    void rotation()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("disposable.jpg");
        QImage source(24, 12, QImage::Format_RGB32);
        source.fill(Qt::green);
        source.setPixelColor(0, 0, Qt::blue);
        source.setColorSpace(QColorSpace::DisplayP3);
        source.setText("Description", "preserve");
        QVERIFY(source.save(path));
        QVERIFY(Imaging::canSave(path));

        QString error;
        QFile file(path);
        QVERIFY(file.open(QFile::ReadOnly));
        const auto original = file.readAll();
        file.close();
        const QImage before = Imaging::load(path, {}, &error);
        QCOMPARE(Imaging::saveRotation(Photo(path), 90), Imaging::SaveResult::Saved);
        const QImage after = Imaging::load(path, {}, &error);
        QSize fullSize;
        QCOMPARE(Imaging::load(path, {20, 10}, &error, &fullSize).size(), QSize(5, 10));
        QCOMPARE(fullSize, QSize(12, 24));
        QCOMPARE(after, before.transformed(QTransform().rotate(90)));
        QCOMPARE(after.colorSpace(), before.colorSpace());
        QCOMPARE(after.text("Description"), before.text("Description"));
        QCOMPARE(Imaging::saveRotation(Photo(path), -90), Imaging::SaveResult::Saved);
        QCOMPARE(Imaging::load(path, {}, &error), before);
        QVERIFY(file.open(QFile::ReadOnly));
        auto restored = file.readAll();
        const int app1 = restored.indexOf("Exif") - 4;
        QVERIFY(app1 >= 0);
        restored.remove(app1, 36);
        QCOMPARE(restored, original);
        file.close();

        // An existing EXIF block with an invalid IFD pointer must be left intact.
        auto damaged = original;
        damaged.insert(2, QByteArray::fromHex("ffe1001045786966000049492a00ffffffff"));
        QVERIFY(file.open(QFile::WriteOnly));
        QCOMPARE(file.write(damaged), damaged.size());
        file.close();
        QCOMPARE(Imaging::saveRotation(Photo(path), 90), Imaging::SaveResult::Unsupported);
        QVERIFY(file.open(QFile::ReadOnly));
        QCOMPARE(file.readAll(), damaged);
    }

    void rawOnWorker()
    {
        const auto bytes = patternDng();
        QTemporaryDir dir;
        const auto path = dir.filePath("pattern.dng");
        QFile file(path);
        QVERIFY(file.open(QFile::WriteOnly));
        QCOMPARE(file.write(bytes), bytes.size());
        file.close();
        auto job = QtConcurrent::run([path] {
            QString error;
            if (!Imaging::rawPreview(path, {320, 320}).isNull())
                return std::pair(QImage(), QString("Unexpected embedded JPEG"));
            auto image = Imaging::load(path, {}, &error);
            return std::pair(image, error);
        });
        QTRY_VERIFY_WITH_TIMEOUT(job.isFinished(), 10000);
        const auto [image, error] = job.result();
        if (error.contains("Install LibRaw"))
            QFAIL("LibRaw unavailable");
        QVERIFY2(!image.isNull(), qPrintable(error));
        QCOMPARE(image.size(), QSize(64, 64));
        QVERIFY(qGray(image.pixel(48, 32)) > qGray(image.pixel(16, 32)));

        QSize original;
        const auto fit = Imaging::load(path, {31, 24}, nullptr, &original);
        QCOMPARE(original, image.size());
        QCOMPARE(fit.size(), QSize(24, 24));
        QVERIFY(qGray(fit.pixel(18, 12)) > qGray(fit.pixel(6, 12)));
    }

    void cameraWhite()
    {
        QTemporaryDir dir;
        QFile file(dir.filePath("photo.dng"));
        QVERIFY(file.open(QFile::WriteOnly));
        QVERIFY(file.write(grayDng({512, 256}, 6)) > 0);
        file.close();
        const auto restore = keepProcessorSetting();
        for (const bool processor : {false, true}) {
            processor ? qputenv("SHOTVIEW_PROCESSOR", "1") : qunsetenv("SHOTVIEW_PROCESSOR");
            for (const QSize bounds : {QSize(), QSize(100, 101)}) {
                QSize original;
                const auto photo = Imaging::load(file.fileName(), bounds, nullptr, &original);
                QCOMPARE(original, QSize(256, 512));
                QCOMPARE(photo.size(), bounds.isEmpty() ? original : QSize(50, 101));
#ifdef Q_OS_MACOS
                QCOMPARE(photo.colorSpace() == QColorSpace::DisplayP3, !processor);
#endif
                const auto srgb = photo.convertedToColorSpace(QColorSpace::SRgb);
                const auto dark = srgb.pixelColor(srgb.width() / 2, srgb.height() / 4);
                const auto light = srgb.pixelColor(srgb.width() / 2, srgb.height() * 3 / 4);
                QVERIFY(light.green() > dark.green() + 40); // The stored left is above.
                const auto [low, high] = std::minmax({dark.red(), dark.green(), dark.blue()});
                QVERIFY2(low > 30 && high < 250 && high - low <= 6, qPrintable(dark.name()));
            }
        }
    }

    void withoutCameraWhite()
    {
        // Daylight leaves the green of this scene. A guess from its average color would remove it.
        auto bytes = grayDng({64, 64}, 1);
        const auto lastTag = 10 + 12 * (qFromLittleEndian<quint16>(bytes.constData() + 8) - 1);
        qToLittleEndian(quint16(65000), bytes.data() + lastTag); // Unknown, in place of AsShotNeutral.
        QTemporaryDir dir;
        QFile file(dir.filePath("photo.dng"));
        QVERIFY(file.open(QFile::WriteOnly));
        QCOMPARE(file.write(bytes), bytes.size());
        file.close();
        const auto color = Imaging::load(file.fileName(), {}, nullptr).pixelColor(16, 32);
        QVERIFY2(color.green() > color.red() + 20 && color.green() > color.blue() + 20,
                 qPrintable(color.name()));
    }

#ifdef Q_OS_MACOS
    void appleCropsMore()
    {
        QTemporaryDir dir;
        QFile file(dir.filePath("photo.dng"));
        QVERIFY(file.open(QFile::WriteOnly));
        QVERIFY(file.write(grayDng({512, 512}, 1, {512, 256})) > 0);
        file.close();
        const auto photo = Imaging::load(file.fileName(), {}, nullptr);
        QCOMPARE(photo.size(), QSize(512, 512));
        QCOMPARE(photo.colorSpace(), QColorSpace(QColorSpace::SRgb));
    }
#endif

    void coversScreen()
    {
        QVERIFY(Imaging::covers({3456, 2304}, {3456, 3456}, {5472, 3648}));
        QVERIFY(Imaging::covers({3200, 2400}, {3456, 3456}, {4640, 3472}));
        QVERIFY(!Imaging::covers({1620, 1080}, {3456, 3456}, {5472, 3648}));
        QVERIFY(!Imaging::covers({1920, 1080}, {3456, 3456}, {1920, 1280}));
        QVERIFY(!Imaging::covers({}, {3456, 3456}, {5472, 3648}));
    }

    void wholePhotoSize()
    {
        QVERIFY(Imaging::isWhole({8192, 5464}, {8191, 5463})); // Canon EOS R5
        QVERIFY(Imaging::isWhole({6000, 4000}, {6024, 4024}));
        QVERIFY(!Imaging::isWhole({60000, 40000}, {6000, 4000}));
        QVERIFY(!Imaging::isWhole({6100, 4066}, {6000, 4000}));
        QVERIFY(!Imaging::isWhole({1620, 1080}, {6000, 4000}));
        QVERIFY(!Imaging::isWhole({4000, 6000}, {6000, 4000}));
        QVERIFY(!Imaging::isWhole({}, {6000, 4000}));
    }

    void sensorDataComplete()
    {
        QVERIFY(Imaging::holdsData(1000, 9000, 10'000));
        QVERIFY(Imaging::holdsData(1000, 9016, 10'000)); // Fujifilm counts 16 bytes too many.
        QVERIFY(!Imaging::holdsData(1000, 9000, 6000));
        QVERIFY(!Imaging::holdsData(8000, 9000, 6000));
        QVERIFY(!Imaging::holdsData(1000, 0, 10'000));
        QVERIFY(!Imaging::holdsData(1000, 5'000'000'000, 4'000'000'000));
    }

    void rawJpegInside_data()
    {
        QTest::addColumn<QByteArray>("bytes");
        QTest::addColumn<bool>("used");
        const auto red = plainJpeg({48, 48}, Qt::red);
        auto huge = red;
        huge.replace(huge.indexOf("\xff\xc0") + 5, 4, QByteArray::fromHex("4e204e20")); // 20,000 square.
        QTest::newRow("covers") << dngWith({{red, {48, 48}}}) << true;
        QTest::newRow("larger one has the right shape")
            << dngWith({{plainJpeg({48, 32}, Qt::blue), {48, 32}}, {plainJpeg({64, 64}, Qt::red), {64, 64}}}) << true;
        QTest::newRow("wrong shape") << dngWith({{plainJpeg({48, 32}, Qt::red), {48, 32}}}) << false;
        QTest::newRow("too small") << dngWith({{plainJpeg({16, 16}, Qt::red), {16, 16}}}) << false;
        QTest::newRow("smaller than listed") << dngWith({{plainJpeg({16, 16}, Qt::red), {48, 48}}}) << false;
        QTest::newRow("no size listed") << dngWith({{red, {0, 0}}}) << false;
        QTest::newRow("damaged") << dngWith({{QByteArray(500, 'x'), {48, 48}}}) << false;
        QTest::newRow("header only") << dngWith({{red.first(20), {48, 48}}}) << false;
        const auto scan = red.indexOf("\xff\xda");
        QTest::newRow("damaged after its scan starts")
            << dngWith({{red.chopped(8) + QByteArray(500, '\0'), {48, 48}}}) << false;
        // The end marker here belongs to a thumbnail in the JPEG's own EXIF.
        auto thumbnailOnly = red.first(scan) + QByteArray(500, '\0');
        thumbnailOnly.insert(2, QByteArray::fromHex("ffe10006ffd90000"));
        QTest::newRow("damaged before its scan") << dngWith({{thumbnailOnly, {48, 48}}}) << false;
        QTest::newRow("padded") << dngWith({{red + QByteArray(400, '\0'), {48, 48}}}) << true;
        QTest::newRow("too many pixels") << dngWith({{huge, {48, 48}}}) << false;
    }

    void rawJpegInside()
    {
        QFETCH(QByteArray, bytes);
        QFETCH(bool, used);
        const auto isRed = [](const QImage &image) {
            const auto color = image.convertedToColorSpace(QColorSpace::SRgb).pixelColor(12, 12);
            return color.red() > 240 && color.green() < 20;
        };
        QTemporaryDir dir;
        QFile file(dir.filePath("photo.dng"));
        QVERIFY(file.open(QFile::WriteOnly));
        QCOMPARE(file.write(bytes), bytes.size());
        file.close();
        const auto restore = keepProcessorSetting();
        for (const bool processor : {false, true}) {
            processor ? qputenv("SHOTVIEW_PROCESSOR", "1") : qunsetenv("SHOTVIEW_PROCESSOR");
            QSize original;
            const auto fit = Imaging::load(file.fileName(), {24, 24}, nullptr, &original);
            QCOMPARE(fit.size(), QSize(24, 24));
            QCOMPARE(original, QSize(64, 64));
            QCOMPARE(isRed(fit), used);
            const auto full = Imaging::load(file.fileName(), {}, nullptr);
            QCOMPARE(full.size(), QSize(64, 64));
            QVERIFY(!isRed(full));
        }
    }

    void rawPreviewStaysSmall()
    {
        QTemporaryDir dir;
        QFile file(dir.filePath("photo.dng"));
        QVERIFY(file.open(QFile::WriteOnly));
        QVERIFY(file.write(dngWith({{plainJpeg({48, 32}, Qt::blue), {48, 32}},
                                    {plainJpeg({64, 64}, Qt::red), {64, 64}}})) > 0);
        file.close();
        QCOMPARE(Imaging::rawPreview(file.fileName(), {24, 24}).size(), QSize(24, 16));
        QCOMPARE(Imaging::rawPreview(file.fileName(), {64, 64}).size(), QSize(64, 64));
    }

    void rawPreviewTurns_data()
    {
        QTest::addColumn<QSize>("stored");
        QTest::addColumn<quint16>("orientation");
        QTest::addColumn<bool>("redAbove");
        QTest::newRow("already turned") << QSize(32, 48) << quint16(6) << true;
        QTest::newRow("upside down") << QSize(48, 32) << quint16(3) << false;
    }

    void rawPreviewTurns()
    {
        QFETCH(QSize, stored);
        QFETCH(quint16, orientation);
        QFETCH(bool, redAbove);
        QTemporaryDir dir;
        QFile file(dir.filePath("photo.dng"));
        QVERIFY(file.open(QFile::WriteOnly));
        QVERIFY(file.write(dngWith({{twoToneJpeg(stored), stored}}, orientation)) > 0);
        file.close();
        const auto preview = Imaging::rawPreview(file.fileName(), {64, 64});
        QCOMPARE(preview.size(), stored);
        const auto above = preview.pixelColor(16, 4), below = preview.pixelColor(16, stored.height() - 4);
        QCOMPARE(above.red() > 200 && above.blue() < 60, redAbove);
        QCOMPARE(below.red() > 200 && below.blue() < 60, !redAbove);
    }

    void rawJpegTurnsOnce()
    {
        // Only the photo's directory and the JPEG's own EXIF say that the camera was held upright.
        auto jpeg = twoToneJpeg({48, 48});
        jpeg.insert(2, QByteArray::fromHex("ffe1002245786966000049492a0008000000"
                                           "0100120103000100000006000000" "00000000"));
        QTemporaryDir dir;
        QFile file(dir.filePath("upright.dng"));
        QVERIFY(file.open(QFile::WriteOnly));
        QVERIFY(file.write(dngWith({{jpeg, {48, 48}}}, 6)) > 0);
        file.close();
        const auto restore = keepProcessorSetting();
        for (const bool processor : {false, true}) {
            processor ? qputenv("SHOTVIEW_PROCESSOR", "1") : qunsetenv("SHOTVIEW_PROCESSOR");
            const auto fit = Imaging::load(file.fileName(), {24, 24}, nullptr);
            QCOMPARE(fit.size(), QSize(24, 24));
            const auto right = fit.pixelColor(20, 12), left = fit.pixelColor(3, 12);
            QVERIFY(right.red() > 200 && right.blue() < 60); // The stored top is on the right.
            QVERIFY(left.blue() > 200 && left.red() < 60);
        }
    }

    void invalidRawOnWorker()
    {
        QTemporaryDir dir;
        const auto path = dir.filePath("invalid.dng");
        QVERIFY(QFile::copy(QString(SAMPLE_DIR) + "/IMG_2845.jpg", path));
        auto job = QtConcurrent::run([path] {
            QString error;
            return Imaging::load(path, {}, &error).isNull() && !error.isEmpty();
        });
        QTRY_VERIFY(job.isFinished());
        QVERIFY(job.result());
    }

#ifdef Q_OS_UNIX
    void downloadingPhotoLeavesOthersReadable_data()
    {
        QTest::addColumn<bool>("details");
        QTest::newRow("details") << true;
        QTest::newRow("load") << false;
    }

    void downloadingPhotoLeavesOthersReadable()
    {
        QFETCH(bool, details);
        QTemporaryDir dir;
        // A pipe without data stands in for a photo that iCloud is still downloading.
        const auto path = dir.filePath("cloud.jpg");
        const auto name = QFile::encodeName(path);
        QCOMPARE(mkfifo(name.constData(), 0600), 0);
        const int pipe = ::open(name.constData(), O_RDWR);
        QVERIFY(pipe >= 0);
        auto waiting = QtConcurrent::run([path, details] {
            if (details)
                Imaging::details(path);
            else
                Imaging::load(path, {}, nullptr);
        });
        QTest::qWait(300);
        const bool blocked = !waiting.isFinished();
        // The interface reads its icons the same way.
        auto other = QtConcurrent::run([] { return QImageReader(SAMPLE_DIR "/IMG_2845.jpg").size(); });
        const bool readable = QTest::qWaitFor([&] { return other.isFinished(); }, 3000);
        // Let the waiting read end, and keep later ones from waiting on the pipe again.
        QFile::remove(path);
        const bool sent = ::write(pipe, "x", 1) == 1;
        ::close(pipe);
        waiting.waitForFinished();
        QVERIFY(sent);
        QVERIFY(blocked);
        QVERIFY(readable);
        QVERIFY(!other.result().isEmpty());
    }
#endif

    void goPro_data()
    {
        QTest::addColumn<QString>("sample");
        QTest::addColumn<QSize>("size");
        QTest::newRow("hero5") << QString("Hero5/GOPR2657.GPR") << QSize(4000, 3000);
        QTest::newRow("hero9") << QString("HERO9/GOPR0002.GPR") << QSize(5568, 4176);
        QTest::newRow("fusion") << QString("Fusion/GPFR7066.GPR") << QSize(3104, 3000);
    }

    void goPro()
    {
        QFETCH(QString, sample);
        QFETCH(QSize, size);
        const auto path = QDir(QStringLiteral(GPR_SAMPLE_DIR)).filePath(sample);
        QVERIFY(Imaging::extensions().contains("gpr"));
        QVERIFY(Imaging::isRaw(path));
        QSize original;
        const auto preview = Imaging::rawPreview(path, {320, 320}, &original);
        QCOMPARE(original, size);
        QCOMPARE(preview.size(), size.scaled({320, 320}, Qt::KeepAspectRatio));
        QVERIFY(preview.colorSpace().isValid());
        QString error;
        QSize originalFit;
        const auto fit = Imaging::load(path, {1920, 1080}, &error, &originalFit);
        QVERIFY2(!fit.isNull(), qPrintable(error));
        QCOMPARE(originalFit, size);
        QCOMPARE(fit.size(), size.scaled({1920, 1080}, Qt::KeepAspectRatio));
        const auto full = Imaging::load(path, {}, &error);
        QVERIFY2(!full.isNull(), qPrintable(error));
        QCOMPARE(full.size(), size);
        QVERIFY(full.colorSpace().isValid());
        QVERIFY(!Imaging::details(path).text.isEmpty());
    }

    void truncatedGoPro()
    {
        QFile sample(QStringLiteral(GPR_SAMPLE_DIR "/HERO7/GOPR9231.GPR"));
        QVERIFY(sample.open(QFile::ReadOnly));
        const auto partial = sample.read(65536);
        QTemporaryDir dir;
        QFile file(dir.filePath("partial.gpr"));
        QVERIFY(file.open(QFile::WriteOnly));
        QCOMPARE(file.write(partial), partial.size());
        file.close();
        QString error;
        QVERIFY(Imaging::rawPreview(file.fileName(), {320, 320}).isNull());
        QVERIFY(Imaging::load(file.fileName(), {}, &error).isNull());
        QVERIFY(!error.isEmpty());
        QVERIFY(file.open(QFile::ReadOnly));
        QCOMPARE(file.readAll(), partial);
    }

    void rejectInvalidInput()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("invalid.jpg");
        QFile file(path);
        QVERIFY(file.open(QFile::WriteOnly));
        QCOMPARE(file.write("invalid"), 7);
        file.close();
        QVERIFY(Imaging::details(path).text.contains("invalid.jpg"));
        QCOMPARE(Imaging::details(dir.filePath("gone.jpg")).text, "gone.jpg");
        QString error;
        QVERIFY(Imaging::load(path, {}, &error).isNull());
        QVERIFY(!error.isEmpty());
        QCOMPARE(Imaging::saveRotation(Photo(path), 90), Imaging::SaveResult::Unsupported);
        QVERIFY(file.open(QFile::ReadOnly));
        QCOMPARE(file.readAll(), QByteArray("invalid"));
    }

    void animation_data()
    {
        QTest::addColumn<QString>("suffix");
        QTest::addColumn<QByteArray>("bytes");
        // Two 1 × 1 frames, red then blue, looping at 50 ms per frame.
        QTest::newRow("gif") << QString("gif") << QByteArray::fromBase64(
            "R0lGODlhAQABAIAAAP8AAAAA/yH/C05FVFNDQVBFMi4wAwEAAAAh+QQABQAAACwAAAAAAQABAAAC"
            "AkQBACH5BAAFAAAALAAAAAABAAEAAAICTAEAOw==");
        QTest::newRow("webp") << QString("webp") << QByteArray::fromBase64(
            "UklGRoQAAABXRUJQVlA4WAoAAAACAAAAAAAAAAAAQU5JTQYAAAAAAAAAAABBTk1GKAAAAAAAAAAAA"
            "AAAAAAAADIAAAJWUDhMDwAAAC8AAAAABxD9j/4HIqL/AQBBTk1GKAAAAAAAAAAAAAAAAAAAADIAA"
            "AJWUDhMDwAAAC8AAAAABxDR//4HIqL/AQA=");
        QTest::newRow("apng") << QString("png") << QByteArray::fromBase64(
            "iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAACGFjVEwAAAACAAAAAPONk3AAAAAaZmNU"
            "TAAAAAAAAAABAAAAAQAAAAAAAAAAAAEAFAAATMe+qgAAAA1JREFUeJxj+M/A8B8ABQAB/4mZPR0AAAAa"
            "ZmNUTAAAAAEAAAABAAAAAQAAAAAAAAAAAAEAFAAA17RUfgAAABFmZEFUAAAAAnicY2Bg+P8fAAMCAf/1"
            "e6XXAAAAAElFTkSuQmCC");
    }

    void animation()
    {
        QFETCH(QString, suffix);
        QFETCH(QByteArray, bytes);
        if (!QImageReader::supportedImageFormats().contains(suffix.toLatin1()))
            QFAIL("Image plugin unavailable");
        QTemporaryDir dir;
        const QString path = dir.filePath("animation." + suffix);
        QFile file(path);
        QVERIFY(file.open(QFile::WriteOnly));
        QCOMPARE(file.write(bytes), bytes.size());
        file.close();
        QCOMPARE(Imaging::saveRotation(Photo(path), 90), Imaging::SaveResult::Unsupported);
        Imaging::Animation animation;
        QSignalSpy frames(&animation, &Imaging::Animation::frameReady);
        animation.start(path);
        QTRY_VERIFY_WITH_TIMEOUT(frames.size() >= 3, 2000);
        animation.stop();
        QCOMPARE(frames.at(0).first().value<QImage>().pixelColor(0, 0), QColor(Qt::red));
        QCOMPARE(frames.at(1).first().value<QImage>().pixelColor(0, 0), QColor(Qt::blue));
        QCOMPARE(frames.at(2).first().value<QImage>().pixelColor(0, 0), QColor(Qt::red));
        const auto count = frames.size();
        QTest::qWait(120);
        QCOMPARE(frames.size(), count);
        QVERIFY(file.open(QFile::ReadOnly));
        QCOMPARE(file.readAll(), bytes);
    }
};

QTEST_GUILESS_MAIN(ImagingTest)
#include "tst_imaging.moc"
