#pragma once

#include "map/maptiles.h"

#include <QImage>

// Draws the map as white lines on nothing, for any thread. The picture reaches from 47 points left of
// the panel, where the photo's room ends, to 43 points right of it; a closer window edge cuts it. It
// fades out at its edges, except at the right, where it stays faint behind the coordinates. data may be
// fetched for a wider scale than view has. Null for a view without a size or a scale.
QImage drawMap(const MapData &data, const MapView &view, qreal pixelRatio);
