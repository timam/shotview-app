#pragma once

#include <QPolygonF>
#include <QString>
#include <QStringList>

#include <vector>

// One thing in a map tile, as far as the map draws it.
struct MapFeature {
    enum Shape { Point, Line, Area } shape;
    // The layer and its class; the name in the app's language, then English, then local.
    QString layer, kind, name;
    int height = 0; // meters, peaks only
    // 0…1 within the tile, and a little past it where the tile overlaps its neighbors. Each point of
    // a Point feature, each line and each ring, the holes of an area too, is a part of its own.
    std::vector<QPolygonF> parts;
    bool ramp = false; // leads onto a larger road, whose class it has
};

// Reads a Mapbox Vector Tile (OpenMapTiles layers), unpacked, as it came from the server. A tile that
// is damaged in anything read here, or over 5 MB or 2 million points, gives nothing. A tile cut
// between two layers can't be told from a shorter one. languages are as QLocale::uiLanguages().
std::vector<MapFeature> readTile(const QByteArray &data, const QStringList &languages);
