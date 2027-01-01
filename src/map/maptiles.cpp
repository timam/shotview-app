#include "map/maptiles.h"

#include <QBuffer>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QHostAddress>
#include <QImageReader>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QNetworkAccessManager>
#include <QNetworkDiskCache>
#include <QNetworkReply>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QTimer>

#include <cmath>
#include <functional>
#include <numbers>
#include <optional>

using namespace std::chrono_literals;

namespace {
constexpr qsizetype maxBytes = 5 * 1024 * 1024; // of one answer, unpacked
// All map tiles of one fetch. Unpacked, all and the largest tile came on 2027-01-01 to 5.14 and
// 1.10 MB in Paris, 4.37 and 0.67 in Tokyo, 1.03 and 0.46 in San Francisco, 0.18 and 0.02 on Skye.
constexpr qsizetype maxMapBytes = 20 * 1024 * 1024;
// A point takes at least 2 bytes of a tile, and up to about 70 in memory as a part of its own.
constexpr qsizetype maxMapPoints = 4'000'000;
constexpr int addressDays = 30;
constexpr double lastLatitude = 85.0511; // where the square web map ends

// Counted in tiles from the date line and the northern edge.
QPointF tilePosition(QPointF place, int zoom)
{
    const double across = 1 << zoom, latitude = qDegreesToRadians(place.y());
    return {(place.x() + 180) / 360 * across,
            (1 - std::asinh(std::tan(latitude)) / std::numbers::pi) / 2 * across};
}

double tileMeters(QPointF place, int zoom)
{
    return 40'075'016 * std::cos(qDegreesToRadians(place.y())) / (1 << zoom);
}

bool isOnMap(QPointF place)
{
    return std::abs(place.x()) <= 180 && std::abs(place.y()) <= lastLatitude;
}

QRectF areaOf(const MapTile &tile, QPointF place)
{
    const auto at = tilePosition(place, tile.zoom);
    const double side = tileMeters(place, tile.zoom);
    // The nearest way around the world, so that the map goes on past the date line.
    const double x = std::remainder(tile.x + .5 - at.x(), 1 << tile.zoom) - .5;
    return {x * side, (tile.y - at.y()) * side, side, side};
}

// Encrypted, except to this computer, where the tests have their server.
bool isSafe(const QUrl &url)
{
    return url.isValid() && url.userInfo().isEmpty()
        && ((url.scheme() == u"https" && !url.host().isEmpty())
            || (url.scheme() == u"http" && QHostAddress(url.host()).isLoopback()));
}

QUrl tileUrl(QString address, const MapTile &tile)
{
    return QUrl(address.replace("{z}", QString::number(tile.zoom))
                    .replace("{x}", QString::number(tile.x))
                    .replace("{y}", QString::number(tile.y)), QUrl::StrictMode);
}

// Tiles come only from the very server that was asked for the address: the one the privacy page names.
bool isTileAddress(const QString &address, const QUrl &server)
{
    const auto url = tileUrl(address, {});
    return address.contains("{z}") && address.contains("{x}") && address.contains("{y}") && isSafe(url)
        && url.scheme() == server.scheme() && url.host() == server.host() && url.port() == server.port();
}

// Nothing for damage, unlike a good tile that holds nothing the map draws.
std::optional<std::vector<MapFeature>> readWholeTile(const QByteArray &data, const QStringList &languages)
{
    // A layer "place" with one nameless point. Layers may follow each other, so it comes out last,
    // and only if everything before it was read.
    static const QByteArray end("\x1a\x10\x0a\x05place\x12\x07\x18\x01\x22\x03\x09\x00\x00", 18);
    auto features = readTile(data + end, languages);
    if (features.empty() || features.back().layer != u"place" || !features.back().name.isEmpty())
        return {};
    features.pop_back();
    return features;
}

std::vector<float> readLand(QByteArray data)
{
    constexpr QSize size(MapData::landSize, MapData::landSize);
    QBuffer buffer(&data);
    QImageReader reader(&buffer, "webp");
    reader.setAutoDetectImageFormat(false);
    if (reader.size() != size)
        return {};
    // The colors are numbers: this only drops transparency and never looks at a color profile.
    const auto image = reader.read().convertToFormat(QImage::Format_RGB32);
    if (image.size() != size)
        return {};
    std::vector<float> heights;
    heights.reserve(size.width() * size.height());
    for (int y = 0; y < size.height(); ++y) {
        const auto *line = reinterpret_cast<const QRgb *>(image.constScanLine(y));
        for (int x = 0; x < size.width(); ++x)
            heights.push_back(qRed(line[x]) * 256 + qGreen(line[x]) + qBlue(line[x]) / 256.f - 32768);
    }
    return heights;
}
} // namespace

QList<MapTile> tilesFor(const MapView &view, int zoom, int most)
{
    if (!isOnMap(view.place))
        return {};
    for (; zoom >= 0; --zoom) {
        const auto at = tilePosition(view.place, zoom);
        const double tiles = view.metersPerPoint / tileMeters(view.place, zoom); // in one point
        const int across = 1 << zoom;
        const double left = std::floor(at.x() - view.dot.x() * tiles);
        const double right = std::floor(at.x() + (view.size.width() - view.dot.x()) * tiles);
        const double top = std::max(0., std::floor(at.y() - view.dot.y() * tiles));
        const double bottom = std::min(across - 1.,
                                       std::floor(at.y() + (view.size.height() - view.dot.y()) * tiles));
        const double count = (right - left + 1) * (bottom - top + 1);
        if (!(tiles > 0) || !(count >= 1))
            return {};
        if (right - left >= across || count > most)
            continue;
        QList<MapTile> found;
        for (int y = int(top); y <= int(bottom); ++y) {
            for (int x = int(left); x <= int(right); ++x)
                found += {zoom, (x + across) % across, y};
        }
        return found;
    }
    return {};
}

// Lives on the thread of its MapTiles, which outlives it.
class TileWorker : public QObject
{
public:
    TileWorker(MapTiles *owner, const QUrl &map, const QUrl &land, const QString &folder,
               std::chrono::milliseconds limit)
        : owner(owner), map(map), land(land.toString() + "/{z}/{x}/{y}.webp"), folder(folder), network(this),
          cache(this), deadline(this)
    {
        // Not given to the network access, which would keep every answer before it is checked, and
        // ask again for tiles that the server calls old.
        cache.setMaximumCacheSize(100 * 1024 * 1024);
        deadline.setSingleShot(true);
        deadline.setInterval(limit);
        connect(&deadline, &QTimer::timeout, this, [this] {
            // Land that is late is flat.
            if (!wanted.isEmpty() && data.tiles.size() == size_t(wanted.size()))
                finish(true);
            else
                finish(false);
        });
    }

    void start(quint64 number, const MapView &view, const QStringList &names)
    {
        stop();
        if (number != owner->latest)
            return;
        current = number;
        languages = names;
        data = {view};
        asked = false;
        deadline.start();
        wanted = tilesFor(view, 13);
        if (wanted.isEmpty())
            return finish(true); // no map this far north or south
        if (!isSafe(map) || !isSafe(tileUrl(land, {})))
            return finish(false);
        const auto at = tilePosition(view.place, 14);
        wanted += {14, int(at.x()) % (1 << 14), qBound(0, int(at.y()), (1 << 14) - 1)};

        // Not before, since this makes folders on the disk.
        if (cache.cacheDirectory().isEmpty())
            cache.setCacheDirectory(folder);
        const QFileInfo saved(addressFile());
        address.clear();
        if (QFile file(saved.filePath()); file.open(QFile::ReadOnly))
            address = QString::fromUtf8(file.read(1000));
        if (!isTileAddress(address, map))
            address.clear();
        const auto age = saved.lastModified().daysTo(QDateTime::currentDateTime());
        if (!address.isEmpty() && age >= 0 && age < addressDays)
            load();
        else
            askAddress();
    }

    void stop()
    {
        deadline.stop();
        abortAll();
        data = {};
        wanted.clear();
    }

private:
    QString addressFile() const { return QDir(folder).filePath("address"); }

    bool isCurrent() const { return deadline.isActive() && current == owner->latest; }

    void abortAll()
    {
        // A reply that is no longer in the set says nothing when it ends.
        for (auto *reply : std::exchange(replies, {}))
            reply->abort();
    }

    void finish(bool good)
    {
        auto result = std::move(data);
        stop();
        QMetaObject::invokeMethod(owner, [owner = owner, number = current, good, result = std::move(result)] {
            if (number != owner->latest)
                return;
            if (good)
                emit owner->ready(result);
            else
                emit owner->failed();
        });
    }

    void finishIfDone()
    {
        if (isCurrent() && replies.isEmpty())
            finish(true);
    }

    // Calls back with a complete answer of the wanted type, or nothing and the status.
    QNetworkReply *get(const QUrl &url, const QByteArray &type,
                       std::function<void(const std::optional<QByteArray> &, int)> done)
    {
        QNetworkRequest request(url);
        request.setHeader(QNetworkRequest::UserAgentHeader, "ShotView/" SHOTVIEW_VERSION);
        request.setRawHeader("Accept-Language", "*"); // Qt would tell the system's language
        request.setAttribute(QNetworkRequest::CookieLoadControlAttribute, QNetworkRequest::Manual);
        request.setAttribute(QNetworkRequest::CookieSaveControlAttribute, QNetworkRequest::Manual);
        request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
        auto *reply = network.get(request);
        replies += reply;
        connect(reply, &QNetworkReply::readyRead, this, [reply] {
            if (reply->bytesAvailable() > maxBytes)
                reply->abort();
        });
        connect(reply, &QNetworkReply::finished, this, [this, reply, type, done = std::move(done)] {
            reply->deleteLater();
            if (!replies.remove(reply))
                return;
            const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            const auto given = reply->header(QNetworkRequest::ContentTypeHeader).toByteArray();
            const auto length = reply->rawHeader("Content-Length");
            std::optional<QByteArray> body;
            if (reply->error() == QNetworkReply::NoError && status == 200
                && given.split(';').first().trimmed().toLower() == type && reply->bytesAvailable() <= maxBytes) {
                body = reply->readAll();
                // The length of a packed answer is not that of the body. Over HTTP/1 Qt also compares it.
                if (!length.isEmpty() && !reply->hasRawHeader("Content-Encoding")
                    && length.toLongLong() != body->size())
                    body.reset();
            }
            done(body, status);
            finishIfDone();
        });
        return reply;
    }

    void askAddress()
    {
        asked = true;
        auto *reply = get(map, "application/json", [this](const std::optional<QByteArray> &body, int) {
            const auto document = QJsonDocument::fromJson(body.value_or(QByteArray())).object();
            const auto found = document["tiles"].toArray().at(0).toString();
            if (found.size() <= 1000 && isTileAddress(found, map)) {
                address = found;
                QSaveFile file(addressFile());
                if (file.open(QFile::WriteOnly)) {
                    file.write(found.toUtf8());
                    file.commit();
                }
            }
            // Without an answer an older address still finds the saved tiles.
            if (address.isEmpty())
                finish(false);
            else
                load();
        });
        // So a silent server leaves time for that: 2 of the 10 s. If the old address turns out to be
        // gone, the rest of the time is for asking again.
        if (!address.isEmpty()) {
            QTimer::singleShot(deadline.intervalAsDuration() / 5, reply, [this, reply] {
                if (!replies.contains(reply))
                    return;
                asked = false;
                reply->abort();
            });
        }
    }

    void load()
    {
        data.tiles.clear();
        data.land.clear();
        mapBytes = mapPoints = 0;
        for (const auto &tile : std::as_const(wanted)) {
            if (!loadTile(tile))
                return;
        }
        // The lines of the land look a little past the edge.
        auto wider = data.view;
        wider.size += QSizeF(4, 4);
        wider.dot += QPointF(2, 2);
        for (const auto &tile : tilesFor(wider, 11, 9)) {
            if (!isCurrent())
                return;
            const auto url = tileUrl(land, tile);
            if (const auto body = saved(url); body && addLand(tile, *body))
                continue;
            get(url, "image/webp", [this, tile, url](const std::optional<QByteArray> &body, int) {
                if (body && addLand(tile, *body))
                    keep(url, *body);
            });
        }
        finishIfDone();
    }

    // False when there is nothing left to do for this fetch.
    bool loadTile(const MapTile &tile)
    {
        if (!isCurrent())
            return false;
        const auto url = tileUrl(address, tile);
        if (const auto body = saved(url); body && addTile(tile, *body))
            return true;
        get(url, "application/vnd.mapbox-vector-tile",
            [this, tile, url](const std::optional<QByteArray> &body, int status) {
            if (body && addTile(tile, *body)) {
                keep(url, *body);
            } else if ((status == 404 || status == 410) && !asked) {
                // The server no longer has this week's version.
                abortAll();
                address.clear();
                askAddress();
            } else {
                finish(false);
            }
        });
        return true;
    }

    bool addTile(const MapTile &tile, const QByteArray &body)
    {
        mapBytes += body.size();
        if (mapBytes > maxMapBytes)
            return false;
        auto features = readWholeTile(body, languages);
        if (!features)
            return false;
        for (const auto &feature : *features) {
            for (const auto &part : feature.parts)
                mapPoints += part.size();
        }
        if (mapPoints > maxMapPoints)
            return false;
        data.tiles.push_back({tile, areaOf(tile, data.view.place), std::move(*features)});
        return true;
    }

    bool addLand(const MapTile &tile, const QByteArray &body)
    {
        auto heights = readLand(body);
        if (heights.empty())
            return false;
        data.land.push_back({areaOf(tile, data.view.place), std::move(heights)});
        return true;
    }

    void keep(const QUrl &url, const QByteArray &body)
    {
        // A server may answer so for a tile it lacks, which may not stay so.
        if (body.isEmpty())
            return;
        QNetworkCacheMetaData about;
        about.setUrl(url);
        about.setRawHeaders({{"Content-Length", QByteArray::number(body.size())}});
        if (auto *file = cache.prepare(about)) {
            file->write(body);
            cache.insert(file);
        }
    }

    std::optional<QByteArray> saved(const QUrl &url)
    {
        const std::unique_ptr<QIODevice> file(cache.data(url));
        if (!file)
            return {};
        const auto body = file->readAll();
        // A file may have been cut by a full disk.
        const auto headers = cache.metaData(url).rawHeaders();
        if (headers.isEmpty() || headers.first().second.toLongLong() != body.size())
            return {};
        return body;
    }

    MapTiles *owner;
    const QUrl map;
    const QString land, folder;
    QNetworkAccessManager network;
    QNetworkDiskCache cache;
    QTimer deadline; // runs as long as a fetch does
    QSet<QNetworkReply *> replies;

    quint64 current = 0;
    QStringList languages;
    QString address;
    bool asked = false;
    QList<MapTile> wanted;
    qsizetype mapBytes = 0, mapPoints = 0;
    MapData data;
};

MapTiles::MapTiles(QObject *parent)
    : MapTiles(QUrl("https://tiles.openfreemap.org/planet"), QUrl("https://tiles.mapterhorn.com"),
               QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + "/map", 10s, parent)
{
}

MapTiles::MapTiles(const QUrl &map, const QUrl &land, const QString &folder, std::chrono::milliseconds limit,
                   QObject *parent)
    : QObject(parent), worker(new TileWorker(this, map, land, folder, limit))
{
    worker->moveToThread(&thread);
    connect(&thread, &QThread::finished, worker, &QObject::deleteLater);
    thread.start();
}

MapTiles::~MapTiles()
{
    ++latest;
    thread.quit();
    thread.wait();
}

void MapTiles::fetch(const MapView &view)
{
    QMetaObject::invokeMethod(worker, [worker = worker, number = ++latest, view,
                                       languages = QLocale().uiLanguages()] { worker->start(number, view, languages); });
}

void MapTiles::cancel()
{
    ++latest;
    QMetaObject::invokeMethod(worker, [worker = worker] { worker->stop(); });
}
