#include "map/mappicture.h"

#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <map>
#include <numbers>

// Everything is a white line; nothing is filled. Lines of land and water are found pixel by pixel. Their
// widths and distances in pixels were chosen at two pixels a point, and grow with the scale of the lines.
namespace {
// Spreads through sums and fails every comparison.
constexpr float noLand = std::numeric_limits<float>::quiet_NaN();
constexpr float evenness = 35; // meters over which heights are evened out, about one height of the data

struct Canvas {
    int width, height;
    double metersPerPixel;
    QPointF place; // in pixels
    float scale; // of the lines of land and water
};

// The scale is chosen near a town, and comes closer without a camera above the map.
bool isCity(const MapView &view)
{
    return view.metersPerPoint < 12;
}

// What one picture may still take, in about microseconds on an M1. Tokyo at 24 m needs a third of it.
// Damaged or hostile tiles could go on for minutes; what is too much for the rest is left out.
struct Budget {
    double left = 600'000;

    bool allows(double cost)
    {
        if (cost > left)
            return false;
        left -= cost;
        return true;
    }
};

// Ten times the panel on a large display; more would only fill the memory. The app stays above 6 m.
bool canDraw(QSizeF pixels, const MapView &view)
{
    return pixels.width() >= 1 && pixels.height() >= 1 && pixels.width() * pixels.height() <= 40'000'000
        && view.metersPerPoint >= 1 && view.metersPerPoint < 1e5;
}

bool isWater(const MapFeature &feature)
{
    return feature.layer == u"water" && feature.kind != u"swimming_pool";
}

// How much of a pixel a line covers whose middle is this far away.
float covered(float distance, float width)
{
    return std::clamp(width / 2 + .5f - distance, 0.f, 1.f);
}

// Evens out along rows and columns, heavier in the middle.
std::vector<float> evened(std::vector<float> heights, int width, int height, double metersPerPixel)
{
    const float reach = float(evenness / metersPerPixel);
    const int most = std::clamp(qRound(reach), 1, 50);
    for (const bool across : {true, false}) {
        std::vector<float> sums(heights.size()), weights(heights.size());
        for (int away = -most; away <= most; ++away) {
            const float weight = std::exp(-2 * away * away / (reach * reach));
            const int dx = across ? away : 0, dy = across ? 0 : away;
            for (int y = std::max(0, -dy); y < height - std::max(0, dy); ++y) {
                const size_t row = size_t(y) * width;
                const float *from = heights.data() + row + qsizetype(dy) * width + dx;
                for (int x = std::max(0, -dx); x < width - std::max(0, dx); ++x) {
                    sums[row + x] += from[x] * weight;
                    weights[row + x] += weight;
                }
            }
        }
        for (size_t i = 0; i < sums.size(); ++i)
            heights[i] = sums[i] / weights[i];
    }
    return heights;
}

// The height at every pixel and one pixel around them, in meters, never below the sea.
std::vector<float> heightsFor(const std::vector<MapData::Land> &land, const Canvas &canvas)
{
    constexpr int side = MapData::landSize;
    QRectF all;
    double tile = 0; // meters
    for (const auto &part : land) {
        if (part.heights.size() == size_t(side) * side && part.area.width() > 0) {
            all |= part.area;
            tile = part.area.width();
        }
    }
    const double tilesAcross = std::round(all.width() / tile), tilesDown = std::round(all.height() / tile);
    if (!(tilesAcross * tilesDown >= 1 && tilesAcross * tilesDown <= 16))
        return {};

    // In one piece, so that lines run on from tile to tile.
    const int across = int(tilesAcross) * side, down = int(tilesDown) * side;
    std::vector<float> joined(size_t(across) * down, noLand);
    for (const auto &part : land) {
        if (part.heights.size() != size_t(side) * side || !(part.area.width() > 0))
            continue;
        const double column = std::round((part.area.x() - all.x()) / tile);
        const double row = std::round((part.area.y() - all.y()) / tile);
        if (!(column >= 0 && column < tilesAcross && row >= 0 && row < tilesDown)) // of another size than the last
            continue;
        const int left = int(column) * side, top = int(row) * side;
        for (int y = 0; y < side; ++y) {
            std::transform(part.heights.begin() + y * side, part.heights.begin() + (y + 1) * side,
                           joined.begin() + size_t(top + y) * across + left, [](float height) {
                return height > -12'000 && height < 9'000 ? std::max(0.f, height) : noLand;
            });
        }
    }

    struct Between {
        int first; // -1 outside
        float part;
    };
    const auto between = [&](int count, double place, double start, int size) {
        std::vector<Between> found;
        for (int i = 0; i < count + 2; ++i) {
            const double at = ((i - .5 - place) * canvas.metersPerPixel - start) / tile * side - .5;
            const int first = std::clamp(int(std::floor(at)), 0, size - 2);
            found.push_back({at >= -.5 && at <= size - .5 ? first : -1, float(std::clamp(at - first, 0., 1.))});
        }
        return found;
    };
    const auto columns = between(canvas.width, canvas.place.x(), all.x(), across);
    const auto rows = between(canvas.height, canvas.place.y(), all.y(), down);
    std::vector<float> heights;
    heights.reserve(columns.size() * rows.size());
    for (const auto &row : rows) {
        for (const auto &column : columns) {
            if (row.first < 0 || column.first < 0) {
                heights.push_back(noLand);
                continue;
            }
            const float *at = joined.data() + size_t(row.first) * across + column.first;
            heights.push_back(std::lerp(std::lerp(at[0], at[1], column.part),
                                        std::lerp(at[across], at[across + 1], column.part), row.part));
        }
    }
    return evened(std::move(heights), canvas.width + 2, canvas.height + 2, canvas.metersPerPixel);
}

// A line or ring in pixels, and about how long it is there.
struct Drawn {
    QPolygonF points;
    double length = 0;
};

// Calls back with each line or ring of a feature that may be seen.
void visit(const MapData::Tile &tile, const MapFeature &feature, const MapView &view, const Canvas &canvas,
           const std::function<void(Drawn &)> &found)
{
    const double side = tile.area.width() / canvas.metersPerPixel;
    const QPointF corner = canvas.place + tile.area.topLeft() / canvas.metersPerPixel;
    const double margin = 2 * canvas.width / view.size.width(); // half the widest line and more
    const QRectF seen = QRectF(0, 0, canvas.width, canvas.height).adjusted(-margin, -margin, margin, margin);
    for (const auto &part : feature.parts) {
        const auto bounds = part.boundingRect();
        // Tiles overlap a little; what is far outside is wrong, and too large to draw.
        if (bounds.left() < -1 || bounds.top() < -1 || bounds.right() > 2 || bounds.bottom() > 2)
            continue;
        if (part.isEmpty() || !QRectF(corner + bounds.topLeft() * side, bounds.size() * side)
                                   .adjusted(-1, -1, 1, 1).intersects(seen))
            continue;
        // Steps within half a pixel can't be seen.
        Drawn drawn{{corner + part.constFirst() * side}};
        for (qsizetype i = 1; i < part.size(); ++i) {
            const auto point = corner + part[i] * side;
            const double step = (point - drawn.points.constLast()).manhattanLength();
            if (step >= .5 || (i == part.size() - 1 && drawn.points.size() == 1)) {
                drawn.points += point;
                drawn.length += step;
            }
        }
        found(drawn);
    }
}

// How far each pixel lies inside an area, in pixels from its edge and .5 more. 0 outside, and empty
// without any such area. Edges come from the whole picture, as the tiles cut their areas at their borders.
std::vector<float> depthIn(const MapData &data, const MapView &view, const Canvas &canvas,
                           Budget &budget, const std::function<bool(const MapFeature &)> &wanted)
{
    QImage shape(canvas.width, canvas.height, QImage::Format_Alpha8);
    shape.fill(0);
    bool any = false;
    QPainter painter(&shape);
    painter.setRenderHint(QPainter::Antialiasing);
    for (const auto &tile : data.tiles) {
        for (const auto &feature : tile.features) {
            if (tile.tile.zoom > 13 || feature.shape != MapFeature::Area || !wanted(feature))
                continue;
            QPainterPath path; // a ring inside another is a hole
            double length = 0;
            visit(tile, feature, view, canvas, [&](Drawn &ring) {
                // Each row sorts all edges that cross it, and then fills what lies between them.
                const auto box = ring.points.boundingRect() & QRectF(shape.rect());
                const double sorting = ring.length * (2 * length + ring.length) / canvas.height;
                if (!budget.allows(1 + ring.points.size() * .5 + ring.length * .1 + sorting * .01
                                   + box.width() * box.height() * .001))
                    return;
                length += ring.length;
                path.addPolygon(ring.points);
            });
            painter.fillPath(path, Qt::white);
            any |= !path.isEmpty();
        }
    }
    painter.end();
    if (!any)
        return {};

    const int width = canvas.width, height = canvas.height;
    std::vector<float> depth(size_t(width) * height);
    std::vector<QPoint> nearest(depth.size(), {-1, -1}); // pixel at the edge
    const auto cover = [&](int x, int y) { return shape.constScanLine(y)[x] / 255.f; };
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            auto &here = depth[size_t(y) * width + x];
            here = cover(x, y);
            if (here <= .5f)
                continue;
            float outside = 1;
            for (const QPoint &next : {QPoint(x - 1, y), QPoint(x + 1, y), QPoint(x, y - 1), QPoint(x, y + 1)}) {
                if (next.x() >= 0 && next.y() >= 0 && next.x() < width && next.y() < height)
                    outside = std::min(outside, cover(next.x(), next.y()));
            }
            if (outside <= .5f) {
                here += outside; // as much of both pixels as the area covers
                nearest[size_t(y) * width + x] = {x, y};
            } else {
                here = 1e4f;
            }
        }
    }
    // The nearest edge is the neighbor's, or nearly so: down and up again, each row in both directions.
    const auto ask = [&](int x, int y, int dx, int dy) {
        const size_t here = size_t(y) * width + x;
        if (depth[here] <= .5f || x + dx < 0 || x + dx >= width)
            return;
        const auto edge = nearest[here + qsizetype(dy) * width + dx];
        if (edge.x() < 0)
            return;
        const float away = std::sqrt(float((edge.x() - x) * (edge.x() - x) + (edge.y() - y) * (edge.y() - y)))
            + depth[size_t(edge.y()) * width + edge.x()];
        if (away < depth[here]) {
            depth[here] = away;
            nearest[here] = edge;
        }
    };
    for (const int step : {1, -1}) {
        for (int row = 0; row < height; ++row) {
            const int y = step > 0 ? row : height - 1 - row;
            for (int x = 0; x < width; ++x) {
                for (int dx = -1; row > 0 && dx <= 1; ++dx)
                    ask(x, y, dx, -step);
                ask(x, y, -1, 0);
            }
            for (int x = width - 1; x >= 0; --x)
                ask(x, y, 1, 0);
        }
    }
    return depth;
}

// Meters between two height lines, so that steep land keeps about 4 points from one to the next.
float heightStep(std::vector<float> slopes, double pixelsPerPoint)
{
    if (slopes.empty())
        return 100;
    const auto steep = slopes.begin() + slopes.size() * 85 / 100;
    std::nth_element(slopes.begin(), steep, slopes.end());
    // A tenth closer is still calm, and twice the step would leave hills empty.
    const double wanted = *steep * 4 * pixelsPerPoint * .9;
    for (const float step : {5, 10, 20, 25, 50}) {
        if (step >= wanted)
            return step;
    }
    return 100;
}

// Height lines, bright and wide where the land faces the light in the north-west, and the lines of
// water and ice.
std::vector<float> landLines(const MapData &data, const MapView &view, const Canvas &canvas, Budget &budget)
{
    const int width = canvas.width, height = canvas.height;
    const float scale = canvas.scale;
    std::vector<float> lines(size_t(width) * height);
    const auto water = depthIn(data, view, canvas, budget, isWater);
    const auto ice = depthIn(data, view, canvas, budget,
                             [](const MapFeature &feature) { return feature.layer == u"landcover"; });
    const auto isLand = [&](size_t pixel) { return water.empty() || water[pixel] <= .5f; };

    if (const auto heights = heightsFor(data.land, canvas); !heights.empty()) {
        // Meters up per pixel to the east and to the south.
        const auto slope = [&](int x, int y) {
            const float *here = heights.data() + size_t(y + 1) * (width + 2) + x + 1;
            return std::pair((here[1] - here[-1]) / 2, (here[width + 2] - here[-width - 2]) / 2);
        };
        std::vector<float> slopes;
        const int apart = std::max(1, qRound(4 * scale));
        for (int y = 0; y < height; y += apart) {
            for (int x = 0; x < width; x += apart) {
                const auto [east, south] = slope(x, y);
                const float steepness = std::hypot(east, south);
                if (isLand(size_t(y) * width + x) && steepness >= 0) // false without land
                    slopes.push_back(steepness);
            }
        }
        const float step = heightStep(std::move(slopes), 2 * scale);
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                const size_t pixel = size_t(y) * width + x;
                const auto [east, south] = slope(x, y);
                const float steepness = std::sqrt(east * east + south * south);
                const float apart = step / steepness; // pixels from line to line
                const float at = heights[size_t(y + 1) * (width + 2) + x + 1] / step;
                if (!(apart < 140 * scale) || !(at >= .5f) || !isLand(pixel))
                    continue;
                const float line = std::round(at);
                const float light = .5f + .5f * (east + south) / (steepness * std::numbers::sqrt2_v<float>);
                lines[pixel] = (.1f + .42f * light * light) * (int(line) % 5 ? 1 : 1.35f)
                    * std::min(1.f, apart / (5 * scale))
                    * covered(std::abs(at - line) * apart, (.8f + 1.5f * light * light) * scale);
            }
        }
    }

    struct Shore {
        float distance, strength, width;
    };
    for (size_t pixel = 0; pixel < water.size(); ++pixel) {
        if (water[pixel] <= 0)
            continue;
        for (const Shore &shore : {Shore{1.2f, .5f, 1.8f}, {10, .32f, 1.3f}, {21, .22f, 1.3f},
                                   {35, .15f, 1.3f}, {53, .1f, 1.3f}})
            lines[pixel] = std::max(lines[pixel], shore.strength
                                    * covered(std::abs(water[pixel] - shore.distance * scale), shore.width * scale));
    }
    for (size_t pixel = 0; pixel < ice.size(); ++pixel) {
        // Dashes of 8 pixels and as much between them, counted from corner to corner.
        const float along = float(pixel % width + pixel / width);
        if (ice[pixel] > 0 && std::fmod(along, 16 * scale) >= 8 * scale)
            lines[pixel] = std::max(lines[pixel], .6f * covered(std::abs(ice[pixel] - 1.5f * scale), 2 * scale));
    }
    return lines;
}

struct Stroke {
    double width = 0, strength = 0; // points
    auto operator<=>(const Stroke &) const = default;
};

Stroke strokeFor(const MapFeature &feature, bool city)
{
    const auto is = [&](auto... names) { return (feature.kind.contains(QLatin1StringView(names)) || ...); };
    if (feature.shape != MapFeature::Line)
        return {};
    if (feature.layer == u"waterway")
        return is("river", "canal") ? Stroke{1, .3} : Stroke{}; // streams would cover the hills with cracks
    if (feature.layer != u"transportation" || feature.kind.size() > 50 || is("rail", "transit", "ferry", "aerial", "pier"))
        return {};
    // Ramps as wide as their motorway would make a knot of every junction.
    if (is("tertiary") || (feature.ramp && is("motorway", "trunk", "primary", "secondary")))
        return {1.1, .75};
    if (is("motorway", "trunk"))
        return {2.4, 1};
    if (is("primary"))
        return {city ? 1.9 : 2.2, 1};
    if (is("secondary"))
        return {1.5, .9};
    if (is("minor"))
        return city ? Stroke{.7, .42} : Stroke{.9, .6};
    return city ? Stroke{} : Stroke{.5, .3};
}

void addLines(std::vector<float> &lines, const MapData &data, const MapView &view, const Canvas &canvas,
              Budget &budget, const std::function<bool(const MapFeature &)> &wanted)
{
    const bool city = isCity(view);
    const double pixelsPerPoint = canvas.width / view.size.width();
    struct Road {
        Stroke stroke;
        const MapData::Tile *tile;
        const MapFeature *feature;
    };
    std::vector<Road> found;
    for (const auto &tile : data.tiles) {
        if (tile.tile.zoom > 13) // brings only names
            continue;
        for (const auto &feature : tile.features) {
            const auto stroke = strokeFor(feature, city);
            if (stroke.width > 0 && wanted(feature))
                found.push_back({stroke, &tile, &feature});
        }
    }
    // The large ones get their share of the time first, and lie on top of the thin ones.
    std::stable_sort(found.begin(), found.end(), [](const Road &a, const Road &b) { return a.stroke > b.stroke; });
    std::map<Stroke, std::vector<QPolygonF>> strokes;
    for (const auto &[stroke, tile, feature] : found) {
        visit(*tile, *feature, view, canvas, [&](Drawn &road) {
            if (budget.allows(1 + road.points.size() * .5 + road.length * stroke.width * pixelsPerPoint * .04))
                strokes[stroke].push_back(std::move(road.points));
        });
    }
    // Drawn solid and weakened together, so that a crossing or a road in two tiles is no brighter.
    QImage layer(canvas.width, canvas.height, QImage::Format_Alpha8);
    for (const auto &[stroke, roads] : strokes) {
        layer.fill(0);
        QPainter painter(&layer);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QPen(Qt::white, stroke.width * pixelsPerPoint, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        // In short pieces, because the time for one grows with the square of its length.
        for (const auto &road : roads) {
            for (qsizetype from = 0; from == 0 || from < road.size() - 1; from += 3)
                painter.drawPolyline(road.constData() + from, int(std::min<qsizetype>(4, road.size() - from)));
        }
        painter.end();
        for (int y = 0; y < canvas.height; ++y) {
            const uchar *from = layer.constScanLine(y);
            float *to = lines.data() + size_t(y) * canvas.width;
            for (int x = 0; x < canvas.width; ++x)
                to[x] += (1 - to[x]) * from[x] / 255.f * float(stroke.strength);
        }
    }
}
} // namespace

QImage drawMap(const MapData &data, const MapView &view, qreal pixelRatio)
{
    const QSizeF size = view.size * pixelRatio;
    if (!canDraw(size, view))
        return {};
    QImage picture(size.toSize(), QImage::Format_ARGB32_Premultiplied);
    if (picture.isNull())
        return {};
    picture.setDevicePixelRatio(pixelRatio);
    // Closer, the same lines are larger, as in a magnifying glass. Only roads keep their widths.
    const double closer = (isCity(view) ? 11 : 24) / view.metersPerPoint;
    const Canvas canvas{picture.width(), picture.height(), view.metersPerPoint / pixelRatio, view.dot * pixelRatio,
                        float(closer * pixelRatio / 2)};
    Budget budget;
    auto lines = landLines(data, view, canvas, budget);
    addLines(lines, data, view, canvas, budget, [](const MapFeature &) { return true; });

    const auto [top, bottom] = fadeOf(view);
    for (int y = 0; y < canvas.height; ++y) {
        const double down = (y + .5) / pixelRatio;
        const double high = std::min(down / top, 1.) * std::clamp((view.size.height() - down) / bottom, 0., 1.);
        auto *line = reinterpret_cast<QRgb *>(picture.scanLine(y));
        for (int x = 0; x < canvas.width; ++x) {
            const double along = (x + .5) / pixelRatio, left = view.size.width() - along;
            const double wide = std::min(along / 120, 1.) * std::clamp(.25 + .75 * (left - 60) / 45, .25, 1.);
            const int alpha = qRound(lines[size_t(y) * canvas.width + x] * high * wide * 255);
            line[x] = qRgba(alpha, alpha, alpha, alpha);
        }
    }
    return picture;
}

MapFade fadeOf(const MapView &view)
{
    // Lower pictures fade over less, so that something stays between.
    return {std::min(130., view.size.height() / 3), std::min(90., view.size.height() / 4)};
}

MapGround groundOf(const MapData &data, const MapView &view)
{
    if (!canDraw(view.size, view))
        return {};
    const QSize size = view.size.toSize();
    const Canvas canvas{size.width(), size.height(), view.metersPerPoint, view.dot, 1};
    Budget budget;
    MapGround ground{canvas.width, canvas.height, depthIn(data, view, canvas, budget, isWater),
                     depthIn(data, view, canvas, budget, [](const MapFeature &feature) {
                         return feature.layer == u"water" && feature.kind == u"ocean";
                     }), {}};
    for (auto *part : {&ground.water, &ground.sea, &ground.roads})
        part->resize(size_t(canvas.width) * canvas.height);
    addLines(ground.roads, data, view, canvas, budget,
             [](const MapFeature &feature) { return feature.layer != u"waterway"; });
    return ground;
}
