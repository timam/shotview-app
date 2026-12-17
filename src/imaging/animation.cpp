#include "imaging.h"

#include <QByteArrayView>
#include <QColorSpace>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QPainter>
#include <QTimer>
#include <QtConcurrentRun>
#include <QtEndian>

#include <memory>

namespace Imaging {
namespace {

struct Frame
{
    QImage pixels;
    int delayMs = 0;
};

// Rebuild one ordinary PNG per frame so Qt handles filtering, color and decompression.
void appendChunk(QByteArray &png, QByteArrayView type, QByteArrayView data)
{
    const quint32 length = qToBigEndian(quint32(data.size()));
    png.append(reinterpret_cast<const char *>(&length), 4);
    const auto start = png.size();
    png.append(type).append(data);
    quint32 crc = 0xffffffff;
    for (const uchar byte : QByteArrayView(png).sliced(start)) {
        crc ^= byte;
        for (int bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320 : 0);
    }
    crc = qToBigEndian(~crc);
    png.append(reinterpret_cast<const char *>(&crc), 4);
}

class Apng
{
public:
    explicit Apng(const QString &path)
    {
        QFile file(path);
        if (!file.open(QFile::ReadOnly) || file.size() > 64 * 1024 * 1024)
            return;
        // acTL must precede the first IDAT, including when the poster is a separate image.
        const auto head = file.peek(33);
        if (head.size() != 33 || !head.startsWith("\x89PNG\r\n\x1a\n")
            || head.mid(12, 4) != "IHDR")
            return;
        file.seek(33);
        while (!file.atEnd()) {
            const auto chunk = file.read(8);
            if (chunk.size() < 8 || chunk.endsWith("IDAT"))
                return;
            const auto length = qFromBigEndian<quint32>(chunk.constData());
            if (chunk.endsWith("acTL") && length == 8) {
                const auto control = file.read(8);
                if (control.size() < 8)
                    return;
                plays = qFromBigEndian<quint32>(control.constData() + 4);
                const quint32 w = qFromBigEndian<quint32>(head.constData() + 16);
                const quint32 h = qFromBigEndian<quint32>(head.constData() + 20);
                if (!w || !h || quint64(w) * h > 16'000'000)
                    return;
                canvas = QImage(w, h, QImage::Format_ARGB32_Premultiplied);
                canvas.fill(Qt::transparent);
                file.seek(0);
                bytes = file.readAll();
                return;
            }
            if (!file.seek(file.pos() + length + 4))
                return;
        }
    }

    Frame next()
    {
        QByteArray png;
        QByteArrayView control;
        QRect area;
        while (bytes.size() - offset >= 12) {
            const auto chunk = QByteArrayView(bytes).sliced(offset);
            const auto length = qFromBigEndian<quint32>(chunk.data());
            if (length > chunk.size() - 12)
                return {};
            const auto type = chunk.sliced(4, 4);
            const auto data = chunk.sliced(8, length);
            if (!control.empty() && (type == "fcTL" || type == "IEND")) {
                if (type == "IEND")
                    offset = plays && --plays == 0 ? bytes.size() : 33;
                appendChunk(png, "IEND", {});
                auto image = QImage::fromData(png, "PNG");
                if (image.isNull())
                    return {};
                if (offset == 33)
                    palette.clear();
                const QImage previous = control[24] == 2 ? canvas : QImage();
                QPainter painter(&canvas);
                if (!control[25])
                    painter.setCompositionMode(QPainter::CompositionMode_Source);
                painter.drawImage(area.topLeft(), image);
                painter.end();
                QImage result = canvas;
                result.setColorSpace(image.colorSpace());
                if (offset == 33) {
                    canvas.fill(Qt::transparent);
                } else if (control[24] == 1) {
                    QPainter clear(&canvas);
                    clear.setCompositionMode(QPainter::CompositionMode_Clear);
                    clear.fillRect(area, Qt::transparent);
                } else if (control[24] == 2) {
                    canvas = previous;
                }
                const auto num = qFromBigEndian<quint16>(control.data() + 20);
                const auto den = qFromBigEndian<quint16>(control.data() + 22);
                return {result, num * 1000 / (den ? den : 100)};
            }
            offset += length + 12;
            if (type == "fcTL") {
                if (length != 26)
                    return {};
                control = data;
                const auto w = qFromBigEndian<quint32>(data.data() + 4);
                const auto h = qFromBigEndian<quint32>(data.data() + 8);
                const auto x = qFromBigEndian<quint32>(data.data() + 12);
                const auto y = qFromBigEndian<quint32>(data.data() + 16);
                if (!w || !h || qint64(x) + w > canvas.width() || qint64(y) + h > canvas.height())
                    return {};
                area = QRect(x, y, w, h);
                png = bytes.first(8);
                QByteArray header(data.data() + 4, 8);
                header.append(bytes.constData() + 24, 5);
                appendChunk(png, "IHDR", header);
                png.append(palette);
            } else if (type == "PLTE" || type == "tRNS" || type == "iCCP" || type == "sRGB") {
                palette.append(chunk.first(length + 12));
                if (!control.empty())
                    png.append(chunk.first(length + 12));
            } else if (type == "IDAT" && !control.empty()) {
                png.append(chunk.first(length + 12));
            } else if (type == "fdAT" && length >= 4 && !control.empty()) {
                appendChunk(png, "IDAT", data.sliced(4));
            }
        }
        return {};
    }

private:
    QByteArray bytes;
    QByteArray palette;
    QImage canvas;
    qsizetype offset = 33;
    quint32 plays = 0;
};

struct Decoder
{
    QString path;
    std::unique_ptr<Apng> apng;
    std::unique_ptr<QImageReader> reader;
    int loops = 0;

    Frame next()
    {
        if (!reader && !apng) {
            reader = std::make_unique<QImageReader>(path);
            if (reader->format() == "png" && !reader->supportsAnimation()) {
                apng = std::make_unique<Apng>(path);
                reader.reset();
            } else {
                loops = reader->loopCount();
            }
        }
        if (apng)
            return apng->next();
        if (!reader->supportsAnimation())
            return {};
        auto pixels = reader->read();
        if (pixels.isNull() && loops && reader->currentImageNumber() >= 0) {
            if (loops > 0)
                --loops;
            reader = std::make_unique<QImageReader>(path);
            pixels = reader->read();
        }
        return {pixels, reader->nextImageDelay()};
    }
};

} // namespace

void Animation::start(const QString &path)
{
    stop();
    const auto suffix = QFileInfo(path).suffix().toLower();
    if (suffix != "gif" && suffix != "webp" && suffix != "png" && suffix != "apng")
        return;
    auto decoder = std::make_shared<Decoder>();
    decoder->path = path;
    auto *timer = new QTimer(this);
    m_playback = timer;
    timer->setSingleShot(true);
    connect(timer, &QTimer::timeout, timer, [this, timer, decoder] {
        (void)QtConcurrent::run([decoder] { return decoder->next(); })
            .then(timer, [this, timer](Frame frame) {
                if (m_playback != timer)
                    return;
                if (frame.pixels.isNull()) {
                    stop();
                    return;
                }
                if (!frame.pixels.colorSpace().isValid())
                    frame.pixels.setColorSpace(QColorSpace::SRgb);
                timer->start(qMax(10, frame.delayMs));
                emit frameReady(frame.pixels);
            });
    });
    timer->start(0);
}

void Animation::stop()
{
    if (m_playback) {
        m_playback->stop();
        m_playback->deleteLater();
        m_playback = nullptr;
    }
}

} // namespace Imaging
