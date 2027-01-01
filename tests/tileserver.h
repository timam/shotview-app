#pragma once

#include <QBuffer>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPoint>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <QUrl>
#include <QtEndian>

#include <algorithm>
#include <chrono>
#include <functional>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

// A small Mapbox Vector Tile writer, so the tests need no downloaded tiles.
inline QByteArray varint(quint64 value)
{
    QByteArray bytes;
    for (; value >= 0x80; value >>= 7)
        bytes += char(value | 0x80);
    return bytes + char(value);
}

inline QByteArray number(int field, quint64 value)
{
    return varint(field << 3) + varint(value);
}

inline QByteArray block(int field, const QByteArray &bytes)
{
    return varint(field << 3 | 2) + varint(bytes.size()) + bytes;
}

inline quint64 zigzag(qint64 value)
{
    return quint64(value) << 1 ^ quint64(value >> 63);
}

// The kinds of value.
inline QByteArray text(const QString &value)
{
    return block(1, value.toUtf8());
}

inline QByteArray floating(float value)
{
    QByteArray bytes = varint(2 << 3 | 5) + QByteArray(4, 0);
    qToLittleEndian(value, bytes.data() + 1);
    return bytes;
}

inline QByteArray real(double value)
{
    QByteArray bytes = varint(3 << 3 | 1) + QByteArray(8, 0);
    qToLittleEndian(value, bytes.data() + 1);
    return bytes;
}

inline QByteArray signedZigzag(qint64 value)
{
    return number(6, zigzag(value));
}

// Move to the first point of each path, line to the others, and close rings.
inline QByteArray geometry(const QList<QList<QPoint>> &paths, bool closed = false)
{
    QByteArray bytes;
    QPoint cursor;
    const auto to = [&](QPoint point) {
        bytes += varint(zigzag(point.x() - cursor.x())) + varint(zigzag(point.y() - cursor.y()));
        cursor = point;
    };
    for (const auto &path : paths) {
        bytes += varint(1 | 1 << 3);
        to(path.first());
        if (path.size() > 1) {
            bytes += varint(2 | (path.size() - 1) << 3);
            for (const auto &point : path.mid(1))
                to(point);
        }
        if (closed)
            bytes += varint(7 | 1 << 3);
    }
    return bytes;
}

struct Made {
    QList<std::pair<QByteArray, QByteArray>> attributes; // key and encoded value
    int type;
    QByteArray geometry;
};

inline QByteArray layer(const QByteArray &name, const QList<Made> &features, int extent = 4096)
{
    QByteArray bytes = block(1, name), table;
    int index = 0;
    for (const auto &feature : features) {
        QByteArray tags;
        for (const auto &[key, value] : feature.attributes) {
            tags += varint(index) + varint(index);
            ++index;
            table += block(3, key) + block(4, value);
        }
        bytes += block(2, number(1, 7) + block(2, tags) + number(3, feature.type) + block(4, feature.geometry));
    }
    return block(3, bytes + table + number(5, extent) + number(15, 2));
}

inline Made point(const QList<std::pair<QByteArray, QByteArray>> &attributes, QPoint at = {2048, 1024})
{
    return {attributes, 1, geometry({{at}})};
}

inline QByteArray peakTile()
{
    return layer("mountain_peak",
                 {point({{"name", text("Bioda Buidhe")}, {"class", text("peak")}, {"ele", signedZigzag(466)}})});
}

inline QByteArray lakeTile()
{
    return layer("water_name", {point({{"name", text("Lago di Braies - Pragser Wildsee")},
                                       {"name:de", text("Pragser Wildsee")},
                                       {"name:en", text("Lake Braies")},
                                       {"name:it", text("Lago di Braies")},
                                       {"name:zh", text(u"布拉耶斯湖"_s)},
                                       {"name:zh-Hant", text(u"布拉耶斯湖 繁"_s)},
                                       {"class", text("lake")}})});
}

inline QByteArray reply(const QByteArray &type, const QByteArray &body, const QByteArray &more = {})
{
    return "HTTP/1.1 200 OK\r\nContent-Type: " + type + "\r\nContent-Length: " + QByteArray::number(body.size())
        + "\r\n" + more + "\r\n" + body;
}

inline const QByteArray tileType = "application/vnd.mapbox-vector-tile";

// Land that rises by a meter with each row and 1/256 m with each column, from 100 m below the sea.
inline QByteArray landTile(QSize size = {512, 512})
{
    QImage image(size, QImage::Format_RGB32);
    for (int y = 0; y < size.height(); ++y) {
        for (int x = 0; x < size.width(); ++x) {
            const int value = (32768 - 100 + y) * 256 + x;
            image.setPixel(x, y, qRgb(value >> 16, value >> 8 & 255, value & 255));
        }
    }
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QBuffer::WriteOnly);
    image.save(&buffer, "WEBP", 100); // 100 is lossless
    return bytes;
}

// Stands in for both map servers on this computer. It answers with good tiles unless told otherwise.
class TileServer : public QTcpServer
{
public:
    TileServer()
    {
        listen(QHostAddress::LocalHost);
        connect(this, &QTcpServer::newConnection, this, [this] {
            auto *socket = nextPendingConnection();
            connect(socket, &QTcpSocket::readyRead, this, [this, socket, asked = QByteArray()]() mutable {
                asked += socket->readAll();
                for (qsizetype end; (end = asked.indexOf("\r\n\r\n")) >= 0; asked = asked.sliced(end + 4)) {
                    requests += asked.first(end);
                    const auto path = requests.last().split(' ').at(1);
                    const auto given = answer ? answer(path) : std::nullopt;
                    const auto bytes = given ? *given : good(path);
                    if (path == "/planet" && addressDelay > 0ms)
                        QTimer::singleShot(addressDelay, socket, [socket, bytes] { socket->write(bytes); });
                    else
                        socket->write(bytes);
                    if (closes)
                        socket->disconnectFromHost();
                }
            });
        });
    }

    QUrl url(const QString &path) const { return QUrl(u"http://127.0.0.1:%1%2"_s.arg(serverPort()).arg(path)); }

    QByteArray planet(const QString &tiles) const
    {
        return reply("application/json", QJsonDocument(QJsonObject{{"tiles", QJsonArray{tiles}}}).toJson());
    }

    QByteArray good(const QByteArray &path) const
    {
        static const auto land = landTile();
        if (path == "/planet")
            return planet(url("/" + version).toString() + "/{z}/{x}/{y}.pbf");
        return path.startsWith("/land/") ? reply("image/webp", land) : reply(tileType, peakTile());
    }

    qsizetype count(const QByteArray &path) const
    {
        return std::count_if(requests.begin(), requests.end(),
                             [&](const QByteArray &request) { return request.startsWith("GET " + path); });
    }

    // Nothing uses the usual answer, and an empty one never comes.
    std::function<std::optional<QByteArray>(const QByteArray &path)> answer;
    bool closes = false;
    std::chrono::milliseconds addressDelay = 0ms;
    QString version = "week1";
    QList<QByteArray> requests;
};
