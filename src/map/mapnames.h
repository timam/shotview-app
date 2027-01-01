#pragma once

#include "map/maptiles.h"

#include <QPointF>
#include <QSizeF>
#include <QString>

#include <functional>
#include <vector>

// A name on the map, in points of the view. Its mark, a dot or a triangle, stands at the point. The text,
// with the height after a space, starts 9 points right of it, or ends 9 points left of it. The photo's
// place has the dot instead: 14 points beside it, its top 2 points below it, and a line break in a long
// name. The name of water stands centered on its point, without a mark.
struct MapName {
    QString text, height;
    QPointF at;
    enum Kind { Place, Peak, Town, Water } kind;
    bool left = false;
};

// The photo's place, with an empty text if it has no name, and up to five names around it. Nothing touches
// another name, the dot or the faded edges. sea is the sea at the photo's place, if any, as regionAt()
// gives it; the one around is looked up where its name stands. measure gives the size of a name as it
// will be drawn, height and line break included. It is called on the calling thread, up to a few hundred
// times: there, QFontMetricsF with a QFont of its own works, and nothing of QML does. Names come from the
// internet: show them as plain text. Draw the height as a text of its own, or it would stand turned
// around behind a name that reads from the right.
std::vector<MapName> chooseNames(const MapData &data, const MapView &view, const QString &sea,
                                 const std::function<QSizeF(const QString &, MapName::Kind)> &measure);

// 11 in a town and 24 elsewhere, 1.6 times closer without a camera above the map.
double metersPerPoint(const MapData &data, bool closer);
