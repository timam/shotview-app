#pragma once

#include <QBuffer>
#include <QByteArray>
#include <QColor>
#include <QImage>
#include <QList>
#include <QSize>
#include <QtEndian>

#include <iterator>
#include <utility>

// A synthetic 64 × 64 Bayer DNG with two brightness levels and no embedded preview.
inline QByteArray patternDng()
{
    return qUncompress(QByteArray::fromBase64(
        "AAAiAHic7c/NDsFAFIbhb6Yi2PhnQ0LsXAU7tgSJq2m650JcyFwWpjqN2VjQxOo9k0m/tHPOM91ul2pI"
        "GumumoxCmSKv8hhla5JX7vidhJzvesiLVGob6ydJx/1GnZB365O6YY6s1It6h1EeRda4PD+TJtGZS5bk"
        "I/y2umbmNd9f0vZckX2b+mX2DQP3vsPUFTMfD2nuWmr6nPoXZ1fMH+rfVf6VPjy/+f5THSquW8WFj4+P"
        "j4+Pj4+Pj4+Pj4+Pj4+Pj4+Pj4+Pj4+Pj4+PX9l/AmecCiM="));
}

// A gray scene, darker on the left, from a sensor that sees half the red and 0.7 of the blue.
// Apple's decoder needs at least 256 × 256 pixels. It follows the crop, and LibRaw doesn't.
inline QByteArray grayDng(QSize size, quint16 orientation, QSize crop = {})
{
    auto bytes = patternDng();
    const auto pixels = 512;
    const auto put = [&bytes](qsizetype at, quint32 value) {
        qToLittleEndian(value, bytes.data() + at);
    };
    const auto length = 2 * size.width() * size.height();
    bytes.resize(pixels + length);
    const int entries = qFromLittleEndian<quint16>(bytes.constData() + 8);
    for (int i = 0; i < entries; ++i) {
        const auto tag = 10 + 12 * i;
        switch (qFromLittleEndian<quint16>(bytes.constData() + tag)) {
        case 256: put(tag + 8, size.width()); break;
        case 257:
        case 278: put(tag + 8, size.height()); break;
        case 274: put(tag + 8, orientation); break;
        case 279: put(tag + 8, length); break;
        case 50717: // The white level, which is the default, makes room for DefaultCropSize.
            if (crop.isEmpty())
                break;
            put(tag, 50720 | 4 << 16);
            put(tag + 4, 2);
            put(tag + 8, 480);
            put(480, crop.width());
            put(484, crop.height());
            break;
        case 50778: // The calibration light makes room for AsShotNeutral.
            put(tag, 50728 | 5 << 16);
            put(tag + 4, 3);
            put(tag + 8, 456);
            for (int at = 456; const quint32 part : {5, 10, 10, 10, 7, 10}) {
                put(at, part);
                at += 4;
            }
            break;
        }
    }
    for (int y = 0; y < size.height(); ++y) {
        for (int x = 0; x < size.width(); ++x) {
            const int light = x < size.width() / 2 ? 1000 : 4000;
            const int color = y % 2 != x % 2 ? 10 : y % 2 ? 7 : 5;
            qToLittleEndian(quint16(light * color), bytes.data() + pixels + 2 * (y * size.width() + x));
        }
    }
    return bytes;
}

struct Preview
{
    QByteArray jpeg;
    QSize listed; // The size the RAW file claims, which may be missing or wrong.
};

// The pattern DNG, turned by an EXIF orientation, with JPEGs inside.
inline QByteArray dngWith(const QList<Preview> &previews, quint16 orientation = 1)
{
    auto bytes = patternDng();
    const auto put = [&bytes](qsizetype at, quint32 value) {
        qToLittleEndian(value, bytes.data() + at);
    };
    const int entries = qFromLittleEndian<quint16>(bytes.constData() + 8);
    for (int i = 0; i < entries; ++i) {
        if (qFromLittleEndian<quint16>(bytes.constData() + 10 + 12 * i) == 274)
            put(18 + 12 * i, orientation);
    }
    auto link = 10 + 12 * entries;
    for (const auto &[jpeg, listed] : previews) {
        const auto data = bytes.size();
        bytes += jpeg;
        bytes.append(bytes.size() % 2, '\0');
        const auto directory = bytes.size();
        const std::pair<quint16, quint32> tags[] = {
            {254, 1}, {256, listed.width()}, {257, listed.height()}, {258, 8}, {259, 7}, {262, 6},
            {273, data}, {277, 3}, {278, listed.height()}, {279, jpeg.size()}};
        put(link, directory);
        link = directory + 2 + 12 * std::size(tags);
        bytes.append(link + 4 - directory, '\0');
        qToLittleEndian(quint16(std::size(tags)), bytes.data() + directory);
        for (qsizetype at = directory + 2; const auto &[tag, value] : tags) {
            put(at, tag | 4 << 16);
            put(at + 4, 1);
            put(at + 8, value);
            at += 12;
        }
    }
    return bytes;
}

inline QByteArray jpegBytes(const QImage &image)
{
    QByteArray bytes;
    QBuffer buffer(&bytes);
    image.save(&buffer, "JPEG");
    return bytes;
}

inline QByteArray plainJpeg(QSize size, QColor color)
{
    QImage image(size, QImage::Format_RGB32);
    image.fill(color);
    return jpegBytes(image);
}

// Red above, blue below, to show how a photo is turned.
inline QByteArray twoToneJpeg(QSize size)
{
    QImage image(size, QImage::Format_RGB32);
    image.fill(Qt::blue);
    for (int y = 0; y < size.height() / 2; ++y) {
        for (int x = 0; x < size.width(); ++x)
            image.setPixelColor(x, y, Qt::red);
    }
    return jpegBytes(image);
}
