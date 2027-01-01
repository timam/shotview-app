#include "map/mapnames.h"

#include "map/mappicture.h"
#include "map/regions.h"

#include <QLineF>
#include <QLocale>
#include <QMap>
#include <QRectF>
#include <QSet>
#include <QTextBoundaryFinder>
#include <QtMath>

#include <algorithm>
#include <cmath>
#include <limits>
#include <tuple>

// Distances are in points unless they say meters.
namespace {
constexpr int most = 5; // around the photo's place
constexpr int longest = 34; // letters of a name around it
constexpr double gap = 4; // between two names

using Kinds = std::initializer_list<QLatin1StringView>;
constexpr Kinds districts{QLatin1StringView("town"), QLatin1StringView("suburb"), QLatin1StringView("quarter"),
                          QLatin1StringView("neighbourhood")};
constexpr Kinds lakes{QLatin1StringView("lake"), QLatin1StringView("bay")};
constexpr Kinds peaks{QLatin1StringView("peak"), QLatin1StringView("volcano")};

struct Found {
    const MapFeature *feature;
    const MapData::Tile *tile;
    QPointF at; // meters, the point nearest to the place
    double away; // meters
};

// Named things of these kinds within a distance in meters, the nearest first.
std::vector<Found> nearest(const MapData &data, QLatin1StringView layer, Kinds kinds, double within)
{
    std::vector<Found> found;
    for (const auto &tile : data.tiles) {
        for (const auto &feature : tile.features) {
            if (feature.layer != layer || feature.name.isEmpty()
                || std::find(kinds.begin(), kinds.end(), feature.kind) == kinds.end())
                continue;
            Found nearest{&feature, &tile, {}, within};
            for (const auto &part : feature.parts) {
                for (const auto &point : part) {
                    const QPointF at = tile.area.topLeft() + point * tile.area.width();
                    const double away = std::hypot(at.x(), at.y());
                    if (away < nearest.away) {
                        nearest.at = at;
                        nearest.away = away;
                    }
                }
            }
            if (nearest.away < within)
                found.push_back(nearest);
        }
    }
    std::stable_sort(found.begin(), found.end(), [](const Found &a, const Found &b) { return a.away < b.away; });
    return found;
}

std::vector<Found> towns(const MapData &data, double within, bool city, bool village)
{
    auto found = nearest(data, QLatin1StringView("place"), districts, within);
    for (const auto &[wanted, kind] : {std::pair(city, QLatin1StringView("city")),
                                       {village, QLatin1StringView("village")}}) {
        if (!wanted)
            continue;
        const auto more = nearest(data, QLatin1StringView("place"), {kind}, within);
        found.insert(found.end(), more.begin(), more.end());
    }
    std::stable_sort(found.begin(), found.end(), [](const Found &a, const Found &b) { return a.away < b.away; });
    return found;
}

bool inTown(const MapData &data)
{
    return !towns(data, 1500, true, false).empty();
}

// In one line, without characters that would turn the direction of what follows. Empty if nothing in it
// can be seen.
QString cleaned(const QString &name)
{
    QString text;
    bool seen = false;
    for (const QChar letter : name.left(100)) { // no name that long fits
        const char16_t code = letter.unicode();
        const bool turns = (code >= 0x202a && code <= 0x202e) || (code >= 0x2066 && code <= 0x2069);
        if (!turns && (letter.isSpace() || letter.category() != QChar::Other_Control))
            text += letter;
        // Joiners belong to Bengali and Persian names, but are none alone.
        seen |= !letter.isSpace() && letter.category() != QChar::Other_Control
            && letter.category() != QChar::Other_Format;
    }
    return seen ? text.simplified() : QString();
}

QString firstName(const std::vector<Found> &found)
{
    for (const auto &one : found) {
        if (const auto name = cleaned(one.feature->name); !name.isEmpty())
            return name;
    }
    return {};
}

QString parkAround(const MapData &data)
{
    for (const auto &tile : data.tiles) {
        const QPointF place = -tile.area.topLeft() / tile.area.width();
        for (const auto &feature : tile.features) {
            if (feature.layer != u"park" || feature.shape != MapFeature::Area)
                continue;
            bool inside = false; // a ring inside another is a hole
            for (const auto &ring : feature.parts)
                inside ^= ring.containsPoint(place, Qt::OddEvenFill);
            if (const auto name = inside ? cleaned(feature.name) : QString(); !name.isEmpty())
                return name;
        }
    }
    return {};
}

QString placeName(const MapData &data, const QString &sea)
{
    if (const auto name = firstName(towns(data, 250, false, true)); !name.isEmpty())
        return name;
    if (const auto name = firstName(towns(data, 250, true, true)); !name.isEmpty())
        return name;
    auto sights = nearest(data, QLatin1StringView("poi"),
                          {QLatin1StringView("attraction"), QLatin1StringView("viewpoint")}, 300);
    for (const auto &more : {nearest(data, QLatin1StringView("water_name"), lakes, 300),
                             nearest(data, QLatin1StringView("mountain_peak"), peaks, 300)})
        sights.insert(sights.end(), more.begin(), more.end());
    std::stable_sort(sights.begin(), sights.end(), [](const Found &a, const Found &b) { return a.away < b.away; });
    if (const auto name = firstName(sights); !name.isEmpty())
        return name;
    if (const auto name = firstName(towns(data, 1500, true, true)); !name.isEmpty())
        return name;
    if (const auto name = parkAround(data); !name.isEmpty())
        return name;
    return cleaned(sea);
}

QString heightText(int meters)
{
    const QLocale locale;
    // British maps give meters too.
    if (locale.measurementSystem() == QLocale::ImperialUSSystem)
        return locale.toString(qRound(meters / .3048)) + QLatin1StringView(" ft");
    return locale.toString(meters) + QLatin1StringView(" m");
}

class Names
{
public:
    Names(const MapData &data, const MapView &view,
          const std::function<QSizeF(const QString &, MapName::Kind)> &measure)
        : data(data), view(view), measure(measure), ground(groundOf(data, view))
    {
        // From the panel's left edge to the coordinates, and where the picture is strong enough.
        const auto [top, bottom] = fadeOf(view);
        area = QRectF(QPointF(47, top * .4), QPointF(view.size.width() - 64, view.size.height() - bottom * .4));
        taken.append(QRectF(view.dot - QPointF(9, 9), QSizeF(18, 18)));
        names.push_back({{}, {}, view.dot, MapName::Place});
        if (isNowhere())
            return;

        const size_t across = ground.width + 1;
        blocked.resize(across * (ground.height + 1));
        for (int y = 0; y < ground.height; ++y) {
            for (int x = 0; x < ground.width; ++x) {
                const size_t pixel = size_t(y) * ground.width + x, at = (y + 1) * across + x + 1;
                blocked[at] = (ground.water[pixel] <= .5f) + (ground.roads[pixel] > .1f)
                    + blocked[at - 1] + blocked[at - across] - blocked[at - across - 1];
            }
        }
    }

    bool isNowhere() const { return ground.width == 0 || !area.isValid(); }

    void addPlace(const QString &name)
    {
        if (name.isEmpty())
            return;
        seen += name;
        QRectF box;
        const auto fits = [&](const QString &text) {
            const auto size = measure(text, MapName::Place);
            for (const bool left : {false, true}) {
                const QRectF there(view.dot + QPointF(left ? -14 - size.width() : 14, 2), size);
                if (!area.contains(there))
                    continue;
                box = there;
                names.front().text = text;
                names.front().left = left;
                return true;
            }
            return false;
        };
        if (!fits(name) && !fits(inTwoLines(name))) {
            // As much of it as there is room for.
            QList<qsizetype> ends;
            QTextBoundaryFinder letters(QTextBoundaryFinder::Grapheme, name);
            while (letters.toNextBoundary() > 0)
                ends += letters.position();
            std::partition_point(ends.begin(), ends.end(), [&](qsizetype end) {
                return fits(inTwoLines(name.left(end).trimmed() + u'…'));
            });
        }
        if (!box.isEmpty())
            taken.append(box);
    }

    // The sea where it is widest and free, by its name there, or the photo's if the table has none.
    void addSea(const QString &sea)
    {
        std::vector<Spot> spots;
        for (double y = std::ceil(area.top()); y < area.bottom(); y += 2) {
            for (double x = std::ceil(area.left()); x < area.right(); x += 2) {
                const QPointF at(x, y);
                const double wide = std::min({double(valueAt(ground.sea, at)), x - area.left(), area.right() - x,
                                              y - area.top(), area.bottom() - y,
                                              std::hypot(x - view.dot.x(), y - view.dot.y())});
                if (wide >= 20)
                    spots.push_back({at, -wide});
            }
        }
        if (spots.empty())
            return;
        const QPointF widest = std::min_element(spots.begin(), spots.end(), byRank)->at - view.dot;
        QString name;
        // The table's coast can be a few kilometers off, so look further out on the same side too.
        for (const int further : {1, 2, 4, 8}) {
            const QPointF away = widest * further * view.metersPerPoint / 111'320; // degrees
            const double east = away.x() / std::cos(qDegreesToRadians(view.place.y()));
            name = cleaned(regionAt({std::remainder(view.place.x() + east, 360), view.place.y() - away.y()}).sea);
            if (!name.isEmpty())
                break;
        }
        if (name.isEmpty())
            name = cleaned(sea);
        addOnWater(name, spots, 20);
    }

    void addTowns()
    {
        const bool town = inTown(data);
        auto found = towns(data, std::numeric_limits<double>::infinity(), !town, !town);
        std::erase_if(found, [&](const Found &one) { return one.away < 40 * view.metersPerPoint; });
        addMarked(found, MapName::Town, 3);
    }

    void addPeaks()
    {
        auto found = nearest(data, QLatin1StringView("mountain_peak"), peaks,
                             std::numeric_limits<double>::infinity());
        std::erase_if(found, [](const Found &one) { return one.feature->height == 0; });
        std::stable_sort(found.begin(), found.end(), [](const Found &a, const Found &b) {
            return a.feature->height > b.feature->height;
        });
        addMarked(found, MapName::Peak, 2);
    }

    void addLakes()
    {
        int tries = 50;
        for (const auto &lake : nearest(data, QLatin1StringView("water_name"), lakes,
                                        std::numeric_limits<double>::infinity())) {
            if (!hasRoomFor(MapName::Water, 2) || tries == 0)
                return;
            // Long ones have a line to write along.
            const auto spots = lake.feature->shape == MapFeature::Line ? along(lake) : waterAround(lake.at);
            constexpr float least = 8; // 16 points across
            if (std::none_of(spots.begin(), spots.end(), [&](const Spot &spot) { return waterAt(spot.at) >= least; }))
                continue;
            --tries;
            addOnWater(nameAround(lake), spots, least);
        }
    }

    void addRivers()
    {
        // One river comes in many pieces.
        QMap<QString, std::vector<Spot>> rivers;
        for (const auto &piece : nearest(data, QLatin1StringView("waterway"),
                                         {QLatin1StringView("river"), QLatin1StringView("canal")},
                                         std::numeric_limits<double>::infinity())) {
            auto spots = along(piece);
            std::erase_if(spots, [&](const Spot &spot) { return QLineF(spot.at, view.dot).length() < 60; });
            if (const auto name = spots.empty() ? QString() : nameAround(piece); !name.isEmpty()) {
                auto &all = rivers[name];
                all.insert(all.end(), spots.begin(), spots.end());
            }
        }
        // The widest first, then the longest.
        std::vector<std::tuple<double, qsizetype, QString>> order;
        for (const auto &[name, spots] : rivers.asKeyValueRange()) {
            QPolygonF line;
            for (const auto &spot : spots)
                line += spot.at;
            const auto reach = line.boundingRect();
            if (std::hypot(reach.width(), reach.height()) < 100) // hardly more than its name
                continue;
            const auto widest = std::min_element(spots.begin(), spots.end(), byRank);
            order.emplace_back(widest->rank, -qsizetype(spots.size()), name);
        }
        std::sort(order.begin(), order.end());
        for (size_t i = 0; i < std::min<size_t>(order.size(), 20) && hasRoomFor(MapName::Water, 2); ++i) {
            const auto &name = std::get<QString>(order[i]);
            addOnWater(name, rivers[name], 0);
        }
    }

    std::vector<MapName> names;

private:
    // Where the middle of a name may be; the lowest rank is the best.
    struct Spot {
        QPointF at;
        double rank;
    };
    static bool byRank(const Spot &a, const Spot &b) { return a.rank < b.rank; }

    QString inTwoLines(const QString &text) const
    {
        QString best = text;
        double least = std::numeric_limits<double>::infinity();
        QTextBoundaryFinder words(QTextBoundaryFinder::Line, text);
        while (words.toNextBoundary() > 0 && words.position() < text.size()) {
            const QString lines = text.left(words.position()).trimmed() + u'\n' + text.mid(words.position()).trimmed();
            if (const double width = measure(lines, MapName::Place).width(); width < least) {
                least = width;
                best = lines;
            }
        }
        return best;
    }

    bool hasRoomFor(MapName::Kind kind, int atMost) const
    {
        return names.size() <= most
            && std::count_if(names.begin(), names.end(),
                             [&](const MapName &name) { return name.kind == kind; }) < atMost;
    }

    bool isFree(const QRectF &box) const
    {
        const auto wide = box.adjusted(-gap, -gap, gap, gap);
        return area.contains(box)
            && std::none_of(taken.begin(), taken.end(), [&](const QRectF &other) { return other.intersects(wide); });
    }

    // Empty if it is too long or on the map already.
    QString nameAround(const Found &found) const
    {
        if (found.feature->name.size() > 2 * longest)
            return {};
        const auto name = cleaned(found.feature->name);
        return name.size() > longest || seen.contains(name) ? QString() : name;
    }

    void add(const MapName &name, const QRectF &box)
    {
        names.push_back(name);
        taken.append(box);
        seen += name.text;
    }

    void addMarked(const std::vector<Found> &found, MapName::Kind kind, int atMost)
    {
        int tries = 50;
        for (const auto &one : found) {
            if (!hasRoomFor(kind, atMost) || tries == 0)
                return;
            const QPointF at = view.dot + one.at / view.metersPerPoint;
            const auto name = isFree({at - QPointF(4, 8), QSizeF(8, 16)}) ? nameAround(one) : QString();
            if (name.isEmpty())
                continue;
            --tries;
            const auto height = kind == MapName::Peak ? heightText(one.feature->height) : QString();
            const auto size = measure(height.isEmpty() ? name : name + u' ' + height, kind);
            for (const bool left : {false, true}) {
                const QRectF box(at - QPointF(left ? 9 + size.width() : 4, size.height() / 2),
                                 QSizeF(size.width() + 13, size.height()));
                if (isFree(box)) {
                    add({name, height, at, kind, left}, box);
                    break;
                }
            }
        }
    }

    // Clear of shores and roads if any spot is, otherwise where the least of the name lies on them.
    void addOnWater(const QString &name, const std::vector<Spot> &spots, float least)
    {
        if (name.isEmpty() || seen.contains(name) || !hasRoomFor(MapName::Water, 2))
            return;
        const auto size = measure(name, MapName::Water);
        QRectF best;
        auto lowest = std::pair(std::numeric_limits<int>::max(), 0.);
        for (const auto &spot : spots) {
            const QRectF box(spot.at - QPointF(size.width(), size.height()) / 2, size);
            if (waterAt(spot.at) < least || !isFree(box))
                continue;
            if (const auto rank = std::pair(blockedIn(box), spot.rank); rank < lowest) {
                lowest = rank;
                best = box;
            }
        }
        if (!best.isEmpty())
            add({name, {}, best.center(), MapName::Water}, best);
    }

    float waterAt(QPointF at) const { return valueAt(ground.water, at); }

    float valueAt(const std::vector<float> &values, QPointF at) const
    {
        const bool inside = at.x() >= 0 && at.y() >= 0 && at.x() < ground.width && at.y() < ground.height;
        return inside ? values[size_t(at.y()) * ground.width + size_t(at.x())] : 0;
    }

    // How many points of a box lie on land or roads.
    int blockedIn(const QRectF &box) const
    {
        const auto whole = box.toAlignedRect() & QRect(0, 0, ground.width, ground.height);
        const size_t across = ground.width + 1, top = whole.top() * across, bottom = (whole.bottom() + 1) * across;
        const size_t left = whole.left(), right = whole.right() + 1;
        return blocked[bottom + right] - blocked[bottom + left] - blocked[top + right] + blocked[top + left];
    }

    // The same water around a point, the nearest first.
    std::vector<Spot> waterAround(QPointF meters)
    {
        constexpr int reach = 60, side = 2 * reach + 1;
        const QPointF middle = view.dot + meters / view.metersPerPoint;
        std::vector<Spot> spots;
        std::vector<bool> asked(side * side);
        const auto ask = [&](int x, int y) {
            const QPointF at = middle + QPointF(x, y);
            if (std::abs(x) > reach || std::abs(y) > reach || waterAt(at) <= .5f)
                return;
            if (const int index = (y + reach) * side + x + reach; !asked[index]) {
                asked[index] = true;
                spots.push_back({at, std::hypot(x, y)});
            }
        };
        if (work > 0)
            ask(0, 0);
        for (size_t i = 0; i < spots.size(); ++i) {
            const QPoint from = (spots[i].at - middle).toPoint();
            for (const QPoint &next : {QPoint(1, 0), QPoint(-1, 0), QPoint(0, 1), QPoint(0, -1)})
                ask(from.x() + next.x(), from.y() + next.y());
        }
        work -= spots.size();
        return spots;
    }

    // Every few points along a line, the widest water first.
    std::vector<Spot> along(const Found &line)
    {
        std::vector<Spot> spots;
        const double side = line.tile->area.width() / view.metersPerPoint;
        const QPointF corner = view.dot + line.tile->area.topLeft() / view.metersPerPoint;
        for (const auto &part : line.feature->parts) {
            for (qsizetype i = 1; i < part.size() && work > 0; ++i) {
                const QPointF from = corner + part[i - 1] * side, step = corner + part[i] * side - from;
                const int count = int(std::max(1., std::min(200., std::ceil(std::hypot(step.x(), step.y()) / 8))));
                for (int j = 0; j < count; ++j) {
                    if (const QPointF at = from + step * j / count; area.contains(at))
                        spots.push_back({at, -waterAt(at)});
                }
                work -= count;
            }
        }
        return spots;
    }

    const MapData &data;
    const MapView &view;
    const std::function<QSizeF(const QString &, MapName::Kind)> &measure;
    const MapGround ground;
    QRectF area; // where names may be
    QList<QRectF> taken;
    QSet<QString> seen;
    std::vector<int> blocked; // points of land and roads above and left of each
    qint64 work = 2'000'000; // points of water still looked at, a few times what a city needs
};
} // namespace

std::vector<MapName> chooseNames(const MapData &data, const MapView &view, const QString &sea,
                                 const std::function<QSizeF(const QString &, MapName::Kind)> &measure)
{
    Names names(data, view, measure);
    if (names.isNowhere())
        return std::move(names.names);
    names.addPlace(placeName(data, sea));
    names.addSea(sea);
    names.addTowns();
    names.addPeaks();
    names.addLakes();
    names.addRivers();
    return std::move(names.names);
}

double metersPerPoint(const MapData &data, bool closer)
{
    return (inTown(data) ? 11 : 24) / (closer ? 1.6 : 1);
}
