#include "models/photoprovider.h"
#include "imaging/imaging.h"
#include "imaging/photoinfo.h"
#include "models/album.h"

#include <QBuffer>
#include <QColorSpace>
#include <QDataStream>
#include <QDir>
#include <QFile>
#include <QImageReader>
#include <QImageWriter>
#include <QOperatingSystemVersion>
#include <qfloat16.h>
#include <QTemporaryDir>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QTest>
#include <QTransform>
#include <QtConcurrentRun>

#include <utility>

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
        const auto jpeg = [](const QImage &image) {
            QByteArray bytes;
            QBuffer buffer(&bytes);
            image.save(&buffer, "JPEG");
            return bytes;
        };
        // A 3:2 photo is red. Its camera thumbnail is blue, between black bars.
        QImage photo(1200, 800, QImage::Format_RGB32);
        photo.fill(Qt::red);
        QImage small(160, 120, QImage::Format_RGB32);
        small.fill(Qt::black);
        for (int y = 7; y < 113; ++y)
            for (int x = 0; x < 160; ++x)
                small.setPixelColor(x, y, Qt::blue);
        const auto picture = jpeg(small);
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
        auto bytes = jpeg(photo);
        QTemporaryDir folder;
        const auto save = [&](const QString &name) {
            QFile file(folder.filePath(name));
            return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size();
        };
        QVERIFY(save("plain.jpg"));
        QVERIFY(Imaging::storedThumbnail(folder.filePath("plain.jpg")).isNull());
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
            QVERIFY(Imaging::details(path).contains(name));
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
        QVERIFY(Imaging::details(file.fileName()).contains("test.hdr"));
    }

    void lightAboveWhite()
    {
        if (QOperatingSystemVersion::current() < QOperatingSystemVersion(QOperatingSystemVersion::MacOS, 15))
            QSKIP("HDR photos need macOS 15");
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
        const auto restore = qScopeGuard([variable, set = qEnvironmentVariableIsSet(variable),
                                          value = qgetenv(variable)] {
            set ? void(qputenv(variable, value)) : void(qunsetenv(variable));
        });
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
        const auto details = Imaging::details(path);
        QVERIFY(details.contains("Camera  QT6"));
        // Without a date from the camera, the file's own date stands in.
        QVERIFY(details.contains("Modified  ") && !details.contains("Taken  "));
        QCOMPARE(Imaging::cameraText("Canon", "Canon EOS R5"), "Canon EOS R5");
        QCOMPARE(Imaging::cameraText("SONY", "ILCE-7M4"), "SONY ILCE-7M4");
        QCOMPARE(Imaging::exifDateText("0000:00:00 00:00:00"), QString());
        QVERIFY(Imaging::exifDateText("2026:08:24 19:42:05").startsWith("24 "));
    }

    void rawMetadata()
    {
        const auto details = Imaging::details(QStringLiteral(GPR_SAMPLE_DIR "/HERO7/GOPR9231.GPR"));
        for (auto label : {"Taken  ", "Camera  GoPro", "ISO  ", "Aperture  ƒ/", "Shutter  1/"})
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
        // A synthetic 64 × 64 Bayer DNG with two brightness levels and no embedded preview.
        const auto bytes = qUncompress(QByteArray::fromBase64(
            "AAAiAHic7c/NDsFAFIbhb6Yi2PhnQ0LsXAU7tgSJq2m650JcyFwWpjqN2VjQxOo9k0m/tHPOM91ul2pI"
            "GumumoxCmSKv8hhla5JX7vidhJzvesiLVGob6ydJx/1GnZB365O6YY6s1It6h1EeRda4PD+TJtGZS5bk"
            "I/y2umbmNd9f0vZckX2b+mX2DQP3vsPUFTMfD2nuWmr6nPoXZ1fMH+rfVf6VPjy/+f5THSquW8WFj4+P"
            "j4+Pj4+Pj4+Pj4+Pj4+Pj4+Pj4+Pj4+Pj4+PX9l/AmecCiM="));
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
        QVERIFY(!Imaging::details(path).isEmpty());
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
        QVERIFY(Imaging::details(path).contains("invalid.jpg"));
        QCOMPARE(Imaging::details(dir.filePath("gone.jpg")), "gone.jpg");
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
