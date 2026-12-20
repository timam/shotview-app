#include "gopro.h"

#include <QCoreApplication>
#include <QFile>
#include <QProcess>
#include <QtEndian>

namespace Imaging {
namespace {

QByteArray decodeTile(QByteArrayView tile, const QString &mode)
{
    QProcess decoder;
    decoder.setStandardErrorFile(QProcess::nullDevice());
    auto program = QCoreApplication::applicationDirPath() + "/shotview-gpr";
#ifdef Q_OS_WIN
    program += ".exe";
#endif
    decoder.start(program, {mode, QString::number(tile.size())});
    if (!decoder.waitForStarted(5000) || decoder.write(tile.data(), tile.size()) != tile.size())
        return {};
    decoder.closeWriteChannel();
    if (!decoder.waitForFinished(15000)) {
        decoder.kill();
        decoder.waitForFinished();
        return {};
    }
    if (decoder.exitStatus() != QProcess::NormalExit || decoder.exitCode() != 0)
        return {};
    return decoder.readAllStandardOutput();
}

} // namespace

QByteArray decodeGoPro(const QString &path, QSize sensor, GoProOutput output)
{
    QFile file(path);
    constexpr int maxBytes = 64 * 1024 * 1024;
    if (sensor.isEmpty() || qint64(sensor.width()) * sensor.height() > 64'000'000
        || !file.open(QIODevice::ReadOnly) || file.size() > maxBytes)
        return {};
    auto bytes = file.read(maxBytes);
    if (bytes.size() < 10 || qFromLittleEndian<quint32>(bytes.constData()) != 0x002a4949)
        return {};

    // GoPro stores one VC-5 tile in the first little-endian TIFF directory.
    // Keep the original color matrices, crop, orientation and camera metadata.
    const auto *data = bytes.constData();
    const qsizetype directory = qFromLittleEndian<quint32>(data + 4);
    if (directory < 8 || directory > bytes.size() - 2)
        return {};
    const auto count = qFromLittleEndian<quint16>(data + directory);
    const qsizetype end = directory + 2 + 12 * count;
    if (end + 4 > bytes.size())
        return {};
    qsizetype compression = 0, byteCount = 0, offset = 0;
    QString pattern;
    for (auto pos = directory + 2; pos < end; pos += 12) {
        const auto tag = qFromLittleEndian<quint16>(data + pos);
        const auto type = qFromLittleEndian<quint16>(data + pos + 2);
        const auto entries = qFromLittleEndian<quint32>(data + pos + 4);
        const auto value = qFromLittleEndian<quint32>(data + pos + 8);
        if (tag == 259 && type == 3 && entries == 1 && (value & 0xffff) == 9)
            compression = pos + 8;
        if (tag == 324 && type == 4 && entries == 1)
            offset = value;
        if (tag == 325 && type == 4 && entries == 1)
            byteCount = pos + 8;
        if (tag == 33422 && type == 1 && entries == 4) {
            if (value == 0x02010100)
                pattern = "rggb";
            else if (value == 0x01000201)
                pattern = "gbrg";
        }
    }
    if (!compression || !byteCount || pattern.isEmpty() || offset < end + 4
        || offset > bytes.size() - 32
        || qFromLittleEndian<quint32>(data + byteCount) != bytes.size() - offset)
        return {};
    const auto tile = QByteArrayView(bytes).sliced(offset);
    if (!tile.startsWith("VC-5") || qFromBigEndian<quint16>(tile.data() + 10) != sensor.width()
        || qFromBigEndian<quint16>(tile.data() + 14) != sensor.height())
        return {};
    if (output == GoProOutput::PreviewRgb)
        return decodeTile(tile, "preview");

    const auto pixels = decodeTile(tile, pattern);
    if (pixels.size() != qint64(sensor.width()) * sensor.height() * 2)
        return {};
    bytes.truncate(offset);
    qToLittleEndian<quint16>(1, bytes.data() + compression);
    qToLittleEndian<quint32>(pixels.size(), bytes.data() + byteCount);
    bytes.append(pixels);
    return bytes;
}

} // namespace Imaging
