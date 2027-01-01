#pragma once

#include "map/maptiles.h"

#include <QImage>

#include <vector>

// Draws the map as white lines on nothing, for any thread. The picture reaches from 47 points left of
// the panel, where the photo's room ends, to 43 points right of it; a closer window edge cuts it. It
// fades out at its edges, except at the right, where it stays faint behind the coordinates. data may be
// fetched for a wider scale than view has. Null for a view without a size or a scale.
QImage drawMap(const MapData &data, const MapView &view, qreal pixelRatio);

// How far the picture fades in from its top and out to its bottom, in points.
struct MapFade {
    double top, bottom;
};
MapFade fadeOf(const MapView &view);

// What lies below each point of a view, row by row. Empty for a view without a size or a scale.
struct MapGround {
    int width = 0, height = 0;
    std::vector<float> water; // points to the shore, thousands if none is seen, and at most .5 on land
    std::vector<float> sea; // the same for the sea alone
    std::vector<float> roads; // more than 0 on a road
};
MapGround groundOf(const MapData &data, const MapView &view);
