#pragma once

#include "map/vectortile.h"

#include <QObject>
#include <QPointF>
#include <QRectF>
#include <QSizeF>
#include <QThread>
#include <QUrl>

#include <atomic>
#include <chrono>
#include <vector>

// What the map shows: a size in points, the photo's place (longitude, latitude) at the dot in it.
struct MapView {
    QPointF place;
    QSizeF size;
    QPointF dot;
    double metersPerPoint;
};

// A square of the web map: 2^zoom across the world from the date line, and as many down.
struct MapTile {
    int zoom, x, y;
    bool operator==(const MapTile &) const = default;
};

// The tiles below a view at the highest zoom, up to the given one, that needs no more than most.
// Empty past 85° north and south, where the web map ends.
QList<MapTile> tilesFor(const MapView &view, int zoom, int most = 25);

// Areas are in meters from the photo's place, x to the east and y to the south, so a point of a
// feature lies at dot + (area.topLeft() + part * area.width()) / metersPerPoint.
struct MapData {
    static constexpr int landSize = 512;
    struct Tile {
        MapTile tile;
        QRectF area;
        std::vector<MapFeature> features;
    };
    struct Land {
        QRectF area;
        std::vector<float> heights; // meters, landSize rows of landSize from the north-west
    };
    MapView view;
    // Up to zoom 13 for everything, and the single zoom 14 tile below the place for more names.
    std::vector<Tile> tiles;
    // Land without a tile is missing here and flat.
    std::vector<Land> land;
};

class TileWorker;

// Fetches the map around a place and keeps its tiles in the app's cache folder. Network, files and
// decoding stay on a thread of its own. Each fetch ends in one ready() or failed(), within 10 s,
// unless cancel() or the next fetch() comes first.
class MapTiles : public QObject
{
    Q_OBJECT

public:
    explicit MapTiles(QObject *parent = nullptr);
    // Other servers and limits, for tests. Plain http is refused except to a loopback address.
    MapTiles(const QUrl &map, const QUrl &land, const QString &folder, std::chrono::milliseconds limit,
             QObject *parent = nullptr);
    ~MapTiles() override;

    void fetch(const MapView &view);
    void cancel();

signals:
    void ready(const MapData &data);
    void failed();

private:
    friend TileWorker;
    std::atomic<quint64> latest = 0; // the fetch whose result still counts
    QThread thread;
    TileWorker *worker;
};
