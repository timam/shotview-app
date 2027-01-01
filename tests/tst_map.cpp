#include "map/mapnames.h"
#include "map/mappicture.h"
#include "map/maptiles.h"
#include "map/regions.h"
#include "map/vectortile.h"

#include <QBuffer>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QFile>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTimer>
#include <QtEndian>
#include <QtTest>

#include <cmath>
#include <functional>
#include <memory>
#include <optional>

// A small Mapbox Vector Tile writer, so the tests need no downloaded tiles.
using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

namespace {
QByteArray varint(quint64 value)
{
    QByteArray bytes;
    for (; value >= 0x80; value >>= 7)
        bytes += char(value | 0x80);
    return bytes + char(value);
}

QByteArray number(int field, quint64 value)
{
    return varint(field << 3) + varint(value);
}

QByteArray block(int field, const QByteArray &bytes)
{
    return varint(field << 3 | 2) + varint(bytes.size()) + bytes;
}

quint64 zigzag(qint64 value)
{
    return quint64(value) << 1 ^ quint64(value >> 63);
}

// The kinds of value.
QByteArray text(const QString &value)
{
    return block(1, value.toUtf8());
}

QByteArray floating(float value)
{
    QByteArray bytes = varint(2 << 3 | 5) + QByteArray(4, 0);
    qToLittleEndian(value, bytes.data() + 1);
    return bytes;
}

QByteArray real(double value)
{
    QByteArray bytes = varint(3 << 3 | 1) + QByteArray(8, 0);
    qToLittleEndian(value, bytes.data() + 1);
    return bytes;
}

QByteArray signedZigzag(qint64 value)
{
    return number(6, zigzag(value));
}

// Move to the first point of each path, line to the others, and close rings.
QByteArray geometry(const QList<QList<QPoint>> &paths, bool closed = false)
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

QByteArray layer(const QByteArray &name, const QList<Made> &features, int extent = 4096)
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

Made point(const QList<std::pair<QByteArray, QByteArray>> &attributes, QPoint at = {2048, 1024})
{
    return {attributes, 1, geometry({{at}})};
}

QByteArray peakTile()
{
    return layer("mountain_peak",
                 {point({{"name", text("Bioda Buidhe")}, {"class", text("peak")}, {"ele", signedZigzag(466)}})});
}

QByteArray lakeTile()
{
    return layer("water_name", {point({{"name", text("Lago di Braies - Pragser Wildsee")},
                                       {"name:de", text("Pragser Wildsee")},
                                       {"name:en", text("Lake Braies")},
                                       {"name:it", text("Lago di Braies")},
                                       {"name:zh", text(u"布拉耶斯湖"_s)},
                                       {"name:zh-Hant", text(u"布拉耶斯湖 繁"_s)},
                                       {"class", text("lake")}})});
}

QByteArray reply(const QByteArray &type, const QByteArray &body, const QByteArray &more = {})
{
    return "HTTP/1.1 200 OK\r\nContent-Type: " + type + "\r\nContent-Length: " + QByteArray::number(body.size())
        + "\r\n" + more + "\r\n" + body;
}

const QByteArray tileType = "application/vnd.mapbox-vector-tile";

// Land that rises by a meter with each row and 1/256 m with each column, from 100 m below the sea.
QByteArray landTile(QSize size = {512, 512})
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

MapView viewAt(QPointF place)
{
    return {place, {435, 436}, {217, 218}, 24};
}

const QPointF skye(-6.2905, 57.6282);

// One app start, on a server and a cache folder that may outlive it.
struct Fetcher {
    Fetcher(const TileServer &server, const QTemporaryDir &folder, std::chrono::milliseconds limit = 10s)
        : tiles(server.url("/planet"), server.url("/land"), folder.path(), limit)
    {
    }
    // Waits for the end of a fetch.
    bool fetch(QPointF place = skye)
    {
        ready.clear();
        failed.clear();
        tiles.fetch(viewAt(place));
        return QTest::qWaitFor([&] { return ready.size() + failed.size() > 0; }, 5000) && failed.isEmpty();
    }
    MapData data() const { return ready.last().first().value<MapData>(); }

    MapTiles tiles;
    QSignalSpy ready{&tiles, &MapTiles::ready};
    QSignalSpy failed{&tiles, &MapTiles::failed};
};
// Land from heights at meters east and south of the place, in tiles that meet at the given corner.
std::vector<MapData::Land> landOf(const std::function<double(double, double)> &height, QPointF corner = {})
{
    constexpr double step = 20; // meters between two heights
    constexpr double side = MapData::landSize * step;
    std::vector<MapData::Land> land;
    for (const QPointF &at : {QPointF(-1, -1), QPointF(0, -1), QPointF(-1, 0), QPointF(0, 0)}) {
        MapData::Land tile{{corner + at * side, QSizeF(side, side)}, {}};
        for (int y = 0; y < MapData::landSize; ++y) {
            for (int x = 0; x < MapData::landSize; ++x)
                tile.heights.push_back(float(height(tile.area.x() + (x + .5) * step, tile.area.y() + (y + .5) * step)));
        }
        land.push_back(std::move(tile));
    }
    return land;
}

// Beside the photo at 1440x980, with a camera above the map.
MapView panelView(double metersPerPoint = 24)
{
    return {{}, {450, 410}, {200, 224}, metersPerPoint};
}

constexpr double tileSide = 4000; // meters

MapData::Tile mapTile(QPoint at, const std::vector<MapFeature> &features = {}, int zoom = 13)
{
    return {{zoom, at.x(), at.y()}, {QPointF(at) * tileSide, QSizeF(tileSide, tileSide)}, features};
}

// A feature in meters from the place, as a part of the tile that starts there.
MapFeature feature(MapFeature::Shape shape, const QString &layer, const QString &kind, QList<QPointF> line,
                   QPoint tile = {})
{
    for (auto &point : line)
        point = point / tileSide - tile;
    return {shape, layer, kind, {}, 0, {line}};
}

QPolygonF circle(QPointF middle, double radius)
{
    QPolygonF ring;
    for (int i = 0; i <= 120; ++i)
        ring += middle + radius * QPointF(std::cos(i * M_PI / 60), std::sin(i * M_PI / 60));
    return ring;
}

// The same area in four tiles that meet at the place, each with only its own part.
std::vector<MapData::Tile> cutAtTiles(const MapFeature &area)
{
    std::vector<MapData::Tile> tiles;
    for (const QPoint &at : {QPoint(-1, -1), QPoint(0, -1), QPoint(-1, 0), QPoint(0, 0)}) {
        auto cut = area;
        cut.parts = {area.parts.front().intersected(QPolygonF(QRectF(at, QSizeF(1, 1)))).translated(-at)};
        tiles.push_back(mapTile(at, {cut}));
    }
    return tiles;
}

// Hills, a coast in the east, a lake, a glacier, a river and roads.
MapData landscape()
{
    MapData data{panelView()};
    data.land = landOf([](double x, double y) {
        return 250 + 200 * std::sin(x / 900) * std::cos(y / 1100) + 120 * std::sin((x + y) / 500) - x / 20;
    });
    data.tiles = cutAtTiles(feature(MapFeature::Area, "water", "lake", circle({-900, 300}, 700)));
    data.tiles.back().features.push_back(feature(MapFeature::Area, "water", "ocean",
                                          QPolygonF(QRectF(2600, 0, 1400, 4000))));
    data.tiles.back().features.push_back(feature(MapFeature::Area, "landcover", "ice", circle({1200, 2000}, 500)));
    data.tiles.back().features.push_back(feature(MapFeature::Line, "waterway", "river", {{0, 900}, {2600, 1500}}));
    data.tiles.back().features.push_back(feature(MapFeature::Line, "transportation", "primary", {{0, 0}, {2400, 3900}}));
    data.tiles.back().features.push_back(feature(MapFeature::Line, "transportation", "minor", {{0, 500}, {2400, 300}}));
    return data;
}

int alphaAt(const QImage &picture, QPointF point)
{
    return qAlpha(picture.pixel((point * picture.devicePixelRatio()).toPoint()));
}

// The mean over an area in points.
double brightness(const QImage &picture, const QRectF &area)
{
    const double ratio = picture.devicePixelRatio();
    const QRect pixels(QPointF(area.topLeft() * ratio).toPoint(), QSizeF(area.size() * ratio).toSize());
    double sum = 0;
    for (int y = pixels.top(); y <= pixels.bottom(); ++y) {
        for (int x = pixels.left(); x <= pixels.right(); ++x)
            sum += qAlpha(picture.pixel(x, y));
    }
    return sum / (pixels.width() * pixels.height());
}

double brightness(const QImage &picture)
{
    return brightness(picture, QRectF({}, picture.deviceIndependentSize()));
}

int largestDifference(const QImage &a, const QImage &b)
{
    int most = 0;
    for (int y = 0; y < a.height(); ++y) {
        for (int x = 0; x < a.width(); ++x)
            most = qMax(most, qAbs(qAlpha(a.pixel(x, y)) - qAlpha(b.pixel(x, y))));
    }
    return most;
}
struct Named {
    QString layer, kind, name;
    QPointF at; // meters
    int height = 0;
};

// Names as points, each in the tile it lies in.
MapData withNames(const QList<Named> &names)
{
    MapData data{panelView()};
    for (const auto &name : names) {
        const QPoint at(qFloor(name.at.x() / tileSide), qFloor(name.at.y() / tileSide));
        auto point = feature(MapFeature::Point, name.layer, name.kind, {name.at}, at);
        point.name = name.name;
        point.height = name.height;
        data.tiles.push_back(mapTile(at, {point}));
    }
    return data;
}

// About what Avenir Next takes.
QSizeF measured(const QString &text, MapName::Kind kind)
{
    const bool place = kind == MapName::Place;
    qsizetype longest = 0;
    const auto lines = text.split(u'\n');
    for (const auto &line : lines)
        longest = qMax(longest, line.size());
    return {longest * (place ? 10.5 : 6.5), lines.size() * (place ? 26. : 16.)};
}

// Where a name and its mark stand.
QRectF areaOf(const MapName &name)
{
    const auto size = measured(name.height.isEmpty() ? name.text : name.text + u' ' + name.height, name.kind);
    if (name.kind == MapName::Water)
        return {name.at - QPointF(size.width(), size.height()) / 2, size};
    if (name.kind == MapName::Place)
        return {name.at + QPointF(name.left ? -14 - size.width() : 14, 2), size};
    const double wide = size.width() + 13;
    return {name.at + QPointF(name.left ? 4 - wide : -4, -size.height() / 2), QSizeF(wide, size.height())};
}

// Says what touches another name, the dot, the photo, the side text or the ends of the map.
QString touching(const std::vector<MapName> &names, const MapView &view = panelView())
{
    const QRectF map(47, 20, view.size.width() - 47 - 64, view.size.height() - 40);
    QList<std::pair<QString, QRectF>> taken{{"dot", QRectF(view.dot - QPointF(9, 9), QSizeF(18, 18))}};
    for (const auto &name : names) {
        if (name.text.isEmpty())
            continue;
        const auto area = areaOf(name);
        if (!map.contains(area))
            return name.text + " leaves the map";
        for (const auto &[other, there] : taken) {
            if (there.intersects(area))
                return name.text + " touches " + other;
        }
        taken.append({name.text, area});
    }
    return {};
}

QStringList texts(const std::vector<MapName> &names)
{
    QStringList texts;
    for (const auto &name : names)
        texts += name.height.isEmpty() ? name.text : name.text + u' ' + name.height;
    return texts;
}

const MapName *find(const std::vector<MapName> &names, const QString &text)
{
    const auto found = std::find_if(names.begin(), names.end(), [&](const MapName &name) { return name.text == text; });
    return found == names.end() ? nullptr : &*found;
}
} // namespace

class MapTest : public QObject
{
    Q_OBJECT

private slots:
    void regionAt_data()
    {
        QTest::addColumn<QPointF>("place");
        QTest::addColumn<QString>("land");
        QTest::addColumn<QString>("sea");
        QTest::newRow("Quiraing") << QPointF(-6.2905, 57.6282) << "Highland, Scotland" << "";
        QTest::newRow("San Francisco") << QPointF(-122.4075, 37.788) << "California, United States" << "";
        QTest::newRow("Dhaka") << QPointF(90.41, 23.81) << "Dhaka, Bangladesh" << "";
        QTest::newRow("harbor of Reine") << QPointF(13.0906, 67.9324) << "Nordland, Norway" << "Norwegian Sea";
        QTest::newRow("off the Golden Gate") << QPointF(-122.6, 37.75) << "" << "Pacific Ocean";
        QTest::newRow("beach of Cox's Bazar") << QPointF(91.95, 21.41) << "Chattogram, Bangladesh" << "Bay of Bengal";
        QTest::newRow("San Francisco Bay") << QPointF(-122.37, 37.79) << "California, United States" << "San Francisco Bay";
        // Natural Earth gives these only the country they belong to, not a unit of it.
        QTest::newRow("Amsterdam") << QPointF(4.9041, 52.3676) << "North Holland, Netherlands" << "";
        QTest::newRow("Seville") << QPointF(-5.9845, 37.3891) << "Seville, Spain" << "";
        QTest::newRow("name said once") << QPointF(7.42, 43.735) << "Monaco" << "Mediterranean Sea";
    }

    void regionAt()
    {
        QFETCH(QPointF, place);
        const auto region = ::regionAt(place);
        QTEST(region.land, "land");
        QTEST(region.sea, "sea");
    }

    void edgesOfTheWorld()
    {
        for (const auto &place : {QPointF(179.99, 0), QPointF(180, 0), QPointF(-180, -90), QPointF(0, 89.9),
                                  QPointF(0, 90), QPointF(180, 90)})
            ::regionAt(place);
        for (const auto &place : {QPointF(181, 0), QPointF(0, -91), QPointF(qQNaN(), 0), QPointF(0, qInf()),
                                  QPointF(-1e300, 1e300)}) {
            const auto region = ::regionAt(place);
            QVERIFY(region.land.isEmpty() && region.sea.isEmpty());
        }
    }

    void cutOrWrongTableGivesNoNames()
    {
        QFile file(":/map/regions.bin");
        QVERIFY(file.open(QFile::ReadOnly));
        const auto table = file.readAll();
        const QPointF skye(-6.2905, 57.6282);
        QCOMPARE(regionIn(table, skye).land, "Highland, Scotland");
        const auto empty = [&](const QByteArray &bytes) {
            const auto region = regionIn(bytes, skye);
            return region.land.isEmpty() && region.sea.isEmpty();
        };
        for (const qsizetype size : {qsizetype(0), qsizetype(3), qsizetype(11), qsizetype(12), qsizetype(100),
                                     table.size() / 2, table.size() - 1})
            QVERIFY(empty(table.first(size)));
        QVERIFY(empty(table + '\0'));
        QVERIFY(empty(QByteArray(table.size(), '\xff')));
        // Magic, the counts of land and sea names, the length of the names.
        for (const int at : {0, 4, 6, 8}) {
            auto wrong = table;
            wrong[at] = '\xff';
            wrong[at + 1] = '\xff';
            QVERIFY(empty(wrong));
        }
        // Runs that don't fill their row, and names that aren't there.
        const auto rows = 12 + qFromLittleEndian<quint32>(table.constData() + 8);
        auto wrong = table;
        for (qsizetype at = rows; at + 2 <= wrong.size();) {
            const int runs = qFromLittleEndian<quint16>(wrong.constData() + at);
            qToLittleEndian(quint16(1), wrong.data() + at + 2);
            at += 2 + 4 * runs;
        }
        QVERIFY(empty(wrong));
    }

    void wrongRuns()
    {
        // One name, and the same runs in every row.
        const auto made = [](int runs, quint16 cells, quint16 name) {
            QByteArray row(2 + 4 * runs, Qt::Uninitialized);
            qToLittleEndian(quint16(runs), row.data());
            for (int run = 0; run < runs; ++run) {
                qToLittleEndian(cells, row.data() + 2 + 4 * run);
                qToLittleEndian(name, row.data() + 4 + 4 * run);
            }
            return QByteArray("RGN1\1\0\0\0\4\0\0\0Here", 16) + row.repeated(9000);
        };
        QCOMPARE(regionIn(made(1, 18000, 1), {}).land, "Here");
        // A name past the end of the list.
        QVERIFY(regionIn(made(1, 18000, 2), {}).land.isEmpty());
        QVERIFY(regionIn(made(1, 18000, 65535), {}).land.isEmpty());
        // More cells than an int counts. One such row is enough, and 9000 would take gigabytes.
        auto wrong = made(1, 18000, 1);
        QByteArray row(2 + 4 * 65535, '\xff');
        wrong.replace(16 + 4500 * 6, 6, row);
        QVERIFY(regionIn(wrong, {}).land.isEmpty());
    }

    void readsTile()
    {
        const auto peaks = readTile(peakTile(), {"en-US"});
        QCOMPARE(peaks.size(), 1);
        const auto &peak = peaks.front();
        QCOMPARE(peak.shape, MapFeature::Point);
        QCOMPARE(peak.layer, "mountain_peak");
        QCOMPARE(peak.kind, "peak");
        QCOMPARE(peak.name, "Bioda Buidhe");
        QCOMPARE(peak.height, 466);
        QCOMPARE(peak.parts, (std::vector{QPolygonF{{0.5, 0.25}}}));
        const auto lakes = readTile(lakeTile(), {"de-DE"});
        QCOMPARE(lakes.size(), 1);
        QCOMPARE(lakes.front().name, "Pragser Wildsee");
        QCOMPARE(lakes.front().kind, "lake");
        QCOMPARE(lakes.front().height, 0);
    }

    void namesInTheAppsLanguage_data()
    {
        QTest::addColumn<QStringList>("languages");
        QTest::addColumn<QString>("name");
        QTest::newRow("region dropped") << QStringList{"de-Latn-DE", "de-DE"} << "Pragser Wildsee";
        QTest::newRow("first language wins") << QStringList{"it-IT", "de"} << "Lago di Braies";
        QTest::newRow("second language") << QStringList{"fr-FR", "de-DE"} << "Pragser Wildsee";
        QTest::newRow("script kept") << QStringList{"zh-Hant-TW", "zh-TW"} << u"布拉耶斯湖 繁"_s;
        QTest::newRow("script dropped") << QStringList{"zh-Hans-CN"} << u"布拉耶斯湖"_s;
        QTest::newRow("else English") << QStringList{"fr-FR"} << "Lake Braies";
        QTest::newRow("no language") << QStringList{} << "Lake Braies";
    }

    void namesInTheAppsLanguage()
    {
        QFETCH(QStringList, languages);
        const auto features = readTile(lakeTile(), languages);
        QCOMPARE(features.size(), 1);
        QTEST(features.front().name, "name");
    }

    void otherNames()
    {
        const auto name = [](const QList<std::pair<QByteArray, QByteArray>> &attributes) {
            return readTile(layer("place", {point(attributes)}), {"fr"}).at(0).name;
        };
        QCOMPARE(name({{"name", text("Local")}, {"name_en", text("English")}}), "English");
        QCOMPARE(name({{"name", text("Local")}, {"name:de", text("Deutsch")}}), "Local");
        QCOMPARE(name({{"name:fr", text("")}, {"name", text("Local")}}), "Local");
        QCOMPARE(name({{"name:fr", signedZigzag(4)}, {"name", text("Local")}}), "Local");
        QCOMPARE(name({{"name", text(QString(1001, 'a'))}}), "");
    }

    void heights_data()
    {
        QTest::addColumn<QByteArray>("value");
        QTest::addColumn<int>("height");
        QTest::newRow("sint") << signedZigzag(466) << 466;
        QTest::newRow("below the sea") << signedZigzag(-28) << -28;
        QTest::newRow("int") << number(4, 466) << 466;
        QTest::newRow("negative int") << number(4, quint64(-28)) << -28;
        QTest::newRow("uint") << number(5, 466) << 466;
        QTest::newRow("float") << floating(465.6f) << 466;
        QTest::newRow("double") << real(465.6) << 466;
        QTest::newRow("text") << text("466") << 0;
        QTest::newRow("bool") << number(7, 1) << 0;
        QTest::newRow("not a number") << real(qQNaN()) << 0;
        QTest::newRow("impossible") << number(5, ~quint64(0)) << 0;
    }

    void heights()
    {
        QFETCH(QByteArray, value);
        const auto features = readTile(layer("mountain_peak", {point({{"ele", value}})}), {});
        QCOMPARE(features.size(), 1);
        QTEST(features.front().height, "height");
    }

    void readsShapes()
    {
        const QList<QList<QPoint>> lines{{{0, 0}, {4096, 8192}}, {{-256, 4096}, {8448, 4096}, {8192, 0}}};
        const QList<QList<QPoint>> rings{{{0, 0}, {8192, 0}, {8192, 8192}}, {{2048, 1024}, {4096, 4096}, {4096, 1024}}};
        const auto tile = layer("transportation", {{{{"class", text("primary")}}, 2, geometry(lines)}}, 8192)
            + layer("water", {{{{"class", text("lake")}}, 3, geometry(rings, true)},
                              // No shape, and nothing to draw.
                              {{}, 0, geometry(lines)},
                              {{}, 2, {}}}, 8192)
            + layer("poi", {{{}, 1, geometry({{{0, 0}}, {{4096, 2048}}})}}, 8192);
        const auto features = readTile(tile, {});
        QCOMPARE(features.size(), 3);
        QCOMPARE(features[0].shape, MapFeature::Line);
        QCOMPARE(features[0].kind, "primary");
        QCOMPARE(features[0].parts, (std::vector{QPolygonF{{0, 0}, {0.5, 1}},
                                                 QPolygonF{{-0.03125, 0.5}, {1.03125, 0.5}, {1, 0}}}));
        QCOMPARE(features[1].shape, MapFeature::Area);
        QCOMPARE(features[1].parts, (std::vector{QPolygonF{{0, 0}, {1, 0}, {1, 1}, {0, 0}},
                                                 QPolygonF{{0.25, 0.125}, {0.5, 0.5}, {0.5, 0.125}, {0.25, 0.125}}}));
        QCOMPARE(features[2].shape, MapFeature::Point);
        QCOMPARE(features[2].parts, (std::vector{QPolygonF{{0, 0}}, QPolygonF{{0.5, 0.25}}}));
    }

    void ramps()
    {
        const auto road = [](const QByteArray &layerName, const QList<std::pair<QByteArray, QByteArray>> &tags) {
            const auto features = readTile(layer(layerName, {{tags, 2, geometry({{{0, 0}, {9, 9}}})}}), {});
            return features.size() == 1 && features.front().ramp;
        };
        const std::pair<QByteArray, QByteArray> motorway{"class", text("motorway")};
        QVERIFY(road("transportation", {motorway, {"ramp", number(4, 1)}}));
        QVERIFY(road("transportation", {{"ramp", signedZigzag(1)}, motorway}));
        QVERIFY(!road("transportation", {motorway}));
        QVERIFY(!road("transportation", {motorway, {"ramp", number(4, 0)}}));
        QVERIFY(!road("transportation", {motorway, {"ramp", text("1")}}));
    }

    void keepsOnlyTheMapsLayers()
    {
        QByteArray tile;
        const QList<QByteArray> kept{"transportation", "water", "waterway", "water_name", "mountain_peak", "place",
                                     "park", "poi"};
        for (const auto &name : kept + QList<QByteArray>{"building", "boundary", "transportation_name", "landuse"})
            tile += layer(name, {point({})});
        tile += layer("landcover", {point({{"class", text("wood")}}), point({{"class", text("ice")}}), point({})});
        // Fields a later version might add.
        tile += number(9, 1) + block(10, "new") + varint(11 << 3 | 5) + "four";
        QList<QByteArray> layers;
        for (const auto &feature : readTile(tile, {}))
            layers += feature.layer.toUtf8();
        QCOMPARE(layers, kept + QList<QByteArray>{"landcover"});
    }

    void badTile_data()
    {
        QTest::addColumn<QByteArray>("tile");
        const auto good = peakTile();
        const auto line = [](const QByteArray &commands, int extent = 4096) {
            return layer("water", {{{}, 2, commands}}, extent);
        };
        const auto feature = [](const QByteArray &tags) {
            return block(3, block(1, "water") + block(2, block(2, tags) + number(3, 1) + block(4, geometry({{{0, 0}}})))
                                 + block(3, "class") + block(4, text("lake")));
        };
        const auto move = varint(9) + varint(0) + varint(0);
        // What the damaged ones are made from is good.
        QCOMPARE(readTile(good, {}).size(), 1);
        QCOMPARE(readTile(line(move), {}).size(), 1);
        QCOMPARE(readTile(feature(varint(0) + varint(0)), {}).size(), 1);
        QTest::newRow("empty") << QByteArray();
        QTest::newRow("length past the end") << good + varint(3 << 3 | 2) + varint(1000) + "short";
        QTest::newRow("huge length") << good + varint(3 << 3 | 2) + varint(~quint64(0));
        QTest::newRow("endless number") << good + QByteArray(11, '\x80') + '\0';
        QTest::newRow("group") << good + varint(1 << 3 | 3);
        QTest::newRow("short fixed") << good + varint(1 << 3 | 1) + "four";
        QTest::newRow("HTML") << QByteArray("<!DOCTYPE html><html><body>Not found</body></html>");
        QByteArray random(1 << 20, Qt::Uninitialized);
        QRandomGenerator generator(1);
        for (auto &byte : random)
            byte = char(generator.generate());
        QTest::newRow("random bytes") << random;
        QTest::newRow("too large") << good + block(9, QByteArray(5 << 20, 'a'));
        QTest::newRow("command count of 2^31") << line(move + varint(2 | quint64(1) << 34) + varint(0) + varint(0));
        QTest::newRow("close count of 2^31") << line(move + varint(7 | quint64(1) << 34));
        QTest::newRow("unknown command") << line(move + varint(3 | 1 << 3));
        QTest::newRow("line from nowhere") << line(varint(2 | 1 << 3) + varint(0) + varint(0));
        QTest::newRow("closing nothing") << line(varint(7 | 1 << 3));
        QTest::newRow("half a point") << line(varint(9) + varint(0));
        QTest::newRow("step over 32 bits") << line(varint(9) + varint(quint64(1) << 32) + varint(0));
        QTest::newRow("no extent") << line(move, 0);
        QTest::newRow("odd tags") << feature(varint(0));
        QTest::newRow("no such key") << feature(varint(1) + varint(0));
        QTest::newRow("no such value") << feature(varint(0) + varint(1));
        QTest::newRow("damaged value") << block(3, block(1, "water") + block(4, varint(3 << 3 | 1) + "four"));
    }

    void badTile()
    {
        QFETCH(QByteArray, tile);
        QElapsedTimer timer;
        timer.start();
        QVERIFY(readTile(tile, {"de-DE"}).empty());
        QVERIFY(timer.elapsed() < 50);
    }

    void sharedTables()
    {
        // As real tiles come: one table of keys and values for all features, here before them, as the extent is.
        const auto feature = [](const QByteArray &tags) {
            return block(2, block(2, tags) + number(3, 1) + block(4, geometry({{{2048, 1024}}})));
        };
        const auto tags = [](std::initializer_list<int> at) {
            QByteArray bytes;
            for (const int i : at)
                bytes += varint(i);
            return bytes;
        };
        const auto tile = block(3, block(1, "mountain_peak") + number(5, 8192) + block(3, "name") + block(3, "class")
                                       + block(3, "ele") + block(3, "name:de") + block(4, text("peak"))
                                       + block(4, text("One")) + block(4, signedZigzag(466)) + block(4, text("Zwei"))
                                       + block(4, text("Two")) + feature(tags({0, 1, 1, 0, 2, 2}))
                                       + feature(tags({2, 2, 3, 3, 1, 0, 0, 4})));
        const auto features = readTile(tile, {"de"});
        QCOMPARE(features.size(), 2);
        QCOMPARE(features[0].name, "One");
        QCOMPARE(features[1].name, "Zwei");
        for (const auto &read : features) {
            QCOMPARE(read.kind, "peak");
            QCOMPARE(read.height, 466);
            QCOMPARE(read.parts, (std::vector{QPolygonF{{0.25, 0.125}}}));
        }
    }

    void floodOfTags()
    {
        // 5 MB of one tag, its key as long as those looked for, and an app with many languages.
        const auto tile = block(3, block(1, "poi")
                                       + block(2, block(2, QByteArray(5'000'000, 0)) + number(3, 1)
                                                      + block(4, geometry({{{0, 0}}})))
                                       + block(3, "name:xx") + block(4, text("a")));
        const QStringList languages{"de-DE", "fr-FR", "it-IT", "es-ES", "pt-PT", "nl-NL",
                                    "sv-SE", "da-DK", "fi-FI", "pl-PL", "cs-CZ", "en-US"};
        QElapsedTimer timer;
        timer.start();
        const auto features = readTile(tile, languages);
        const auto took = timer.elapsed();
        qInfo() << "read in" << took << "ms";
        QCOMPARE(features.size(), 1);
        // The limit for hostile tiles within the caps, in a release build.
        QVERIFY(took < 100);
    }

    void cutAndChangedTiles()
    {
        const auto tile = lakeTile();
        for (qsizetype size = 0; size < tile.size(); ++size)
            QVERIFY(readTile(tile.first(size), {"de"}).empty());
        // A cut between layers leaves the layers before it; anywhere else, nothing.
        const auto two = peakTile() + tile;
        for (qsizetype size = 0; size < two.size(); ++size)
            QCOMPARE(readTile(two.first(size), {"de"}).size(), size == peakTile().size() ? 1 : 0);
        // Any byte changed: whatever comes out, nothing is read out of bounds (run with sanitizers).
        for (qsizetype at = 0; at < two.size(); ++at) {
            for (const int byte : {0x00, 0x01, 0x07, 0x7f, 0x80, 0xff}) {
                auto changed = two;
                changed[at] = char(byte);
                readTile(changed, {"de"});
            }
        }
    }

    void atMostTwoMillionPoints()
    {
        const auto line = [](int points) {
            return layer("water", {{{}, 2, varint(9) + QByteArray(2, 0) + varint(2 | quint64(points - 1) << 3)
                                               + QByteArray(2 * (points - 1), 0)}});
        };
        const auto most = readTile(line(2'000'000), {});
        QCOMPARE(most.size(), 1);
        QCOMPARE(most.front().parts.front().size(), 2'000'000);
        QVERIFY(readTile(line(2'000'001), {}).empty());
    }

    void tilesFor_data()
    {
        QTest::addColumn<QPointF>("place");
        QTest::addColumn<int>("zoom");
        QTest::addColumn<int>("landZoom");
        QTest::addColumn<MapTile>("middle"); // the tile the place lies in, from the formula of the web map
        QTest::newRow("Skye") << skye << 13 << 11 << MapTile{13, 3952, 2483};
        QTest::newRow("equator") << QPointF(0.01, -0.01) << 13 << 11 << MapTile{13, 4096, 4096};
        QTest::newRow("date line") << QPointF(179.99, 0.01) << 13 << 11 << MapTile{13, 8191, 4095};
        QTest::newRow("other side") << QPointF(-180, 0.01) << 13 << 11 << MapTile{13, 0, 4095};
        QTest::newRow("latitude 84.9") << QPointF(10, 84.9) << 10 << 9 << MapTile{10, 540, 4};
        QTest::newRow("top of the map") << QPointF(10, 85.05) << 10 << 10 << MapTile{10, 540, 0};
    }

    void tilesFor()
    {
        QFETCH(QPointF, place);
        QFETCH(MapTile, middle);
        const auto tiles = ::tilesFor(viewAt(place), 13);
        QVERIFY(!tiles.isEmpty() && tiles.size() <= 25);
        QVERIFY(tiles.contains(middle));
        const int across = 1 << tiles.first().zoom;
        for (const auto &tile : tiles) {
            QTEST(tile.zoom, "zoom");
            QVERIFY(tile.x >= 0 && tile.x < across && tile.y >= 0 && tile.y < across);
            QCOMPARE(tiles.count(tile), 1);
        }
        const auto land = ::tilesFor(viewAt(place), 11, 9);
        QVERIFY(!land.isEmpty() && land.size() <= 9);
        QTEST(land.first().zoom, "landZoom");
    }

    void noTiles()
    {
        for (const auto &place : {QPointF(10, 89), QPointF(10, 90), QPointF(10, -90), QPointF(10, 91),
                                  QPointF(qQNaN(), 0), QPointF(1e300, 0), QPointF(0, qInf())})
            QVERIFY(::tilesFor(viewAt(place), 13).isEmpty());
        auto view = viewAt(skye);
        for (const double scale : {0., -1., 1e300, qQNaN(), qInf()}) {
            view.metersPerPoint = scale;
            QVERIFY(::tilesFor(view, 13).isEmpty());
        }
    }

    void fetches()
    {
        QTemporaryDir folder;
        TileServer server;
        const auto check = [](const MapData &data) {
            const auto tiles = ::tilesFor(data.view, 13);
            QCOMPARE(data.view.place, skye);
            QCOMPARE(data.tiles.size(), tiles.size() + 1);
            QCOMPARE(std::count_if(data.tiles.begin(), data.tiles.end(), [](const auto &tile) {
                // The photo's place, at 0, 0, is in one tile of each zoom.
                return tile.area.contains(0, 0);
            }), 2);
            for (const auto &tile : data.tiles) {
                QCOMPARE(tile.features.size(), 1);
                QCOMPARE(tile.features.front().name, "Bioda Buidhe");
                QVERIFY(tile.tile.zoom == 14 ? tile.area.contains(0, 0) : tiles.contains(tile.tile));
                // 40075 km around the equator, less by the cosine of the latitude.
                QVERIFY(qAbs(tile.area.width() * (1 << tile.tile.zoom) - 21'455'000) < 10'000);
            }
            QVERIFY(!data.land.empty() && data.land.size() <= 9);
            for (const auto &land : data.land) {
                QCOMPARE(land.heights.size(), 512 * 512);
                QCOMPARE(land.heights[0], -100.f);
                QCOMPARE(land.heights[3 * 512 + 128], -96.5f);
            }
        };
        {
            Fetcher app(server, folder);
            QVERIFY(app.fetch());
            check(app.data());
            QCOMPARE(server.count("/planet"), 1);
            const auto asked = server.requests.size();
            QCOMPARE(asked, 1 + qsizetype(app.data().tiles.size() + app.data().land.size()));
            QVERIFY(app.fetch());
            QCOMPARE(server.requests.size(), asked);
        }
        Fetcher app(server, folder);
        server.close();
        qDeleteAll(server.findChildren<QTcpSocket *>());
        QVERIFY(app.fetch());
        check(app.data());
        QVERIFY(!app.fetch({12.0854, 46.6943}));
        QCOMPARE(app.failed.size(), 1);
    }

    void acrossTheDateLine()
    {
        QTemporaryDir folder;
        TileServer server;
        Fetcher app(server, folder);
        for (const double longitude : {179.99, -179.99}) {
            QVERIFY(app.fetch({longitude, 0.01}));
            QRectF all;
            for (const auto &tile : app.data().tiles)
                all |= tile.area;
            QVERIFY(all.contains(QRectF(-217 * 24, -218 * 24, 435 * 24, 436 * 24)));
            QVERIFY(all.width() < 25'000);
        }
    }

    void nothingToFetch()
    {
        QTemporaryDir folder;
        TileServer server;
        Fetcher app(server, folder);
        QVERIFY(app.fetch({10, 89}));
        QVERIFY(app.data().tiles.empty() && app.data().land.empty());
        QVERIFY(server.requests.isEmpty());
    }

    void packedAndEmptyTiles()
    {
        QTemporaryDir folder;
        TileServer server;
        server.answer = [](const QByteArray &path) -> std::optional<QByteArray> {
            if (path.contains("/14/"))
                return reply(tileType, {});
            if (path.endsWith(".pbf"))
                return reply(tileType + "; charset=binary", qCompress(peakTile()).sliced(4), "Content-Encoding: deflate\r\n");
            return {};
        };
        Fetcher app(server, folder);
        QVERIFY(app.fetch());
        for (const auto &tile : app.data().tiles)
            QCOMPARE(tile.features.size(), tile.tile.zoom == 14 ? 0 : 1);
    }

    // Answers that are no tile.
    void hotelPage_data()
    {
        QTest::addColumn<QByteArray>("bad");
        QTest::addColumn<bool>("closes");
        const QByteArray page = "<!DOCTYPE html><html><body>Welcome! Please sign in.</body></html>";
        const auto cut = [](QByteArray whole, int bytes) { return whole.chopped(bytes); };
        const auto tile = peakTile() + lakeTile();
        QTest::newRow("page") << reply("text/html", page) << false;
        QTest::newRow("page said to be a tile") << reply(tileType, page) << false;
        QTest::newRow("tile said to be a page") << reply("text/html", tile) << false;
        QTest::newRow("sign in elsewhere") << "HTTP/1.1 302 Found\r\nLocation: /elsewhere\r\nContent-Length: 0\r\n\r\n"_ba << false;
        QTest::newRow("not found") << "HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\n\r\n"_ba << false;
        QTest::newRow("part") << reply(tileType, tile).replace("200 OK", "206 Partial Content") << false;
        // Cut between two layers, what is left is a good tile.
        QTest::newRow("cut") << cut(reply(tileType, tile), lakeTile().size()) << true;
        const auto chunk = [](const QByteArray &bytes) { return QByteArray::number(bytes.size(), 16) + "\r\n" + bytes + "\r\n"; };
        const auto chunked = "HTTP/1.1 200 OK\r\nContent-Type: " + tileType + "\r\nTransfer-Encoding: chunked\r\n\r\n";
        QTest::newRow("cut chunks") << chunked + chunk(peakTile()) << true;
        const auto packed = reply(tileType, qCompress(tile).sliced(4), "Content-Encoding: deflate\r\n");
        QTest::newRow("cut and packed") << cut(packed, 20) << true;
        QTest::newRow("damaged") << reply(tileType, cut(tile, 1)) << false;
        // The reader adds 18 bytes of its own, which a layer cut by as many would take for its rest.
        QTest::newRow("damaged to fit") << reply(tileType, cut(tile, 18)) << false;
        QTest::newRow("endless") << chunked + chunk(QByteArray(6 << 20, 'a')) << false;
        QTest::newRow("too large") << reply(tileType, peakTile() + block(9, QByteArray(6 << 20, 'a'))) << false;
    }

    void hotelPage()
    {
        QFETCH(QByteArray, bad);
        QFETCH(bool, closes);
        QTemporaryDir folder;
        TileServer server;
        server.answer = [&](const QByteArray &path) -> std::optional<QByteArray> {
            server.closes = closes && path.endsWith(".pbf");
            if (path.startsWith("/land/"))
                return "HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\n\r\n"_ba;
            return path.endsWith(".pbf") ? std::optional(bad) : std::nullopt;
        };
        {
            Fetcher app(server, folder);
            QVERIFY(!app.fetch());
            QCOMPARE(app.failed.size(), 1);
        }
        QCOMPARE(server.count("/elsewhere"), 0);
        QVERIFY(!QDirIterator(folder.path(), {"*.d"}, QDir::Files, QDirIterator::Subdirectories).hasNext());
        server.answer = {};
        server.closes = false;
        Fetcher app(server, folder);
        QVERIFY(app.fetch());
    }

    void hotelPageForTheAddress_data()
    {
        QTest::addColumn<QByteArray>("type");
        QTest::addColumn<QString>("address"); // {server} is this one
        QTest::newRow("page") << "text/html"_ba << "{server}/week1/{z}/{x}/{y}.pbf";
        QTest::newRow("empty") << "application/json"_ba << "";
        QTest::newRow("without numbers") << "application/json"_ba << "{server}/week1/tile.pbf";
        QTest::newRow("not encrypted") << "application/json"_ba << "http://tiles.invalid/{z}/{x}/{y}.pbf";
        QTest::newRow("another server") << "application/json"_ba << "https://tiles.invalid/{z}/{x}/{y}.pbf";
        QTest::newRow("another port") << "application/json"_ba << "http://127.0.0.1:1/{z}/{x}/{y}.pbf";
        QTest::newRow("by name") << "application/json"_ba << "http://localhost:{port}/{z}/{x}/{y}.pbf";
        QTest::newRow("file") << "application/json"_ba << "file:///{z}/{x}/{y}.pbf";
    }

    void hotelPageForTheAddress()
    {
        QFETCH(QByteArray, type);
        QFETCH(QString, address);
        QTemporaryDir folder;
        TileServer server;
        address.replace("{server}", server.url("").toString()).replace("{port}", QString::number(server.serverPort()));
        server.answer = [&](const QByteArray &path) {
            return path == "/planet" ? std::optional(server.planet(address).replace("application/json", type)) : std::nullopt;
        };
        Fetcher app(server, folder);
        QVERIFY(!app.fetch());
        QCOMPARE(app.failed.size(), 1);
        QCOMPARE(server.requests.size(), 1);
        server.answer = {};
        QVERIFY(app.fetch());
        QCOMPARE(server.count("/planet"), 2);
    }

    void onlyEncrypted()
    {
        QTemporaryDir folder;
        TileServer server;
        // This computer by its name is not surely this computer.
        const auto named = [&](const QString &path) { return QUrl(u"http://localhost:%1%2"_s.arg(server.serverPort()).arg(path)); };
        MapTiles map(named("/planet"), server.url("/land"), folder.path(), 10s);
        MapTiles land(server.url("/planet"), named("/land"), folder.path(), 10s);
        for (auto *tiles : {&map, &land}) {
            QSignalSpy failed(tiles, &MapTiles::failed);
            tiles->fetch(viewAt(skye));
            QTRY_COMPARE(failed.size(), 1);
        }
        QVERIFY(server.requests.isEmpty());
    }

    void withoutLand_data()
    {
        QTest::addColumn<QByteArray>("bad");
        QTest::newRow("sea") << "HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\n\r\n"_ba;
        QTest::newRow("page") << reply("text/html", "<html>");
        QTest::newRow("no picture") << reply("image/webp", "<html>");
        QTest::newRow("another size") << reply("image/webp", landTile({256, 512}));
        QByteArray png;
        QBuffer buffer(&png);
        buffer.open(QBuffer::WriteOnly);
        QImage(512, 512, QImage::Format_RGB32).save(&buffer, "PNG");
        QTest::newRow("another format") << reply("image/webp", png);
        const auto land = landTile();
        QTest::newRow("cut") << reply("image/webp", land.first(land.size() / 2));
    }

    void withoutLand()
    {
        QFETCH(QByteArray, bad);
        QTemporaryDir folder;
        TileServer server;
        server.answer = [&](const QByteArray &path) { return path.startsWith("/land/") ? std::optional(bad) : std::nullopt; };
        Fetcher app(server, folder);
        QVERIFY(app.fetch());
        QVERIFY(app.data().land.empty());
        // Not kept either.
        server.answer = {};
        QVERIFY(app.fetch());
        QVERIFY(!app.data().land.empty());
    }

    void damagedCache()
    {
        QTemporaryDir folder;
        TileServer server;
        Fetcher app(server, folder);
        QVERIFY(app.fetch());
        int files = 0;
        QDirIterator kept(folder.path(), {"*.d"}, QDir::Files, QDirIterator::Subdirectories);
        while (kept.hasNext()) {
            // The disk was full or the power went.
            QFile file(kept.next());
            QVERIFY(file.resize(file.size() - 10));
            ++files;
        }
        QCOMPARE(files, app.data().tiles.size() + app.data().land.size());
        server.requests.clear();
        QVERIFY(app.fetch());
        QCOMPARE(server.requests.size(), files);
    }

    void cancels()
    {
        QTemporaryDir folder;
        TileServer server;
        Fetcher app(server, folder);
        app.tiles.fetch(viewAt(skye));
        app.tiles.cancel();
        // The answer hangs, and comes too late.
        server.answer = [](const QByteArray &) { return QByteArray(); };
        app.tiles.fetch(viewAt(skye));
        QTRY_COMPARE(server.count("/planet"), 1);
        app.tiles.cancel();
        QTest::qWait(200);
        QCOMPARE(app.ready.size() + app.failed.size(), 0);
        // The result is on its way to this thread already.
        server.answer = {};
        QVERIFY(app.fetch());
        app.ready.clear();
        app.tiles.fetch(viewAt(skye));
        QThread::msleep(300);
        app.tiles.cancel();
        QTest::qWait(100);
        QCOMPARE(app.ready.size() + app.failed.size(), 0);
    }

    void onlyTheLastPhoto()
    {
        QTemporaryDir folder;
        TileServer server;
        Fetcher app(server, folder);
        for (int photo = 0; photo < 10; ++photo) {
            app.tiles.fetch(viewAt({double(photo), 45}));
            QTest::qWait(photo); // some get as far as asking
        }
        QVERIFY(app.fetch());
        QTest::qWait(100);
        QCOMPARE(app.ready.size(), 1);
        QCOMPARE(app.data().view.place, skye);
        QVERIFY(app.failed.isEmpty());
    }

    void givesUpInTime()
    {
        QTemporaryDir folder;
        TileServer server;
        QByteArray silent = ".pbf";
        server.answer = [&](const QByteArray &path) {
            return path.contains(silent) ? std::optional(QByteArray()) : std::nullopt;
        };
        QElapsedTimer timer;
        timer.start();
        {
            Fetcher app(server, folder, 300ms);
            QVERIFY(!app.fetch());
            QCOMPARE(app.failed.size(), 1);
            const auto elapsed = timer.elapsed();
            // Qt's timers may be 5% early.
            QVERIFY2(elapsed >= 280 && elapsed < 1500, qPrintable(QString::number(elapsed)));
        }
        // Land that never comes doesn't cost the map.
        QTemporaryDir other;
        silent = "/land/";
        Fetcher app(server, other, 300ms);
        QVERIFY(app.fetch());
        QVERIFY(app.data().land.empty() && !app.data().tiles.empty());
    }

    void oldAddressWhenTheServerIsSilent()
    {
        QTemporaryDir folder;
        TileServer server;
        QVERIFY(Fetcher(server, folder).fetch());
        QFile file(folder.filePath("address"));
        QVERIFY(file.open(QFile::ReadWrite));
        QVERIFY(file.setFileTime(QDateTime::currentDateTime().addDays(-31), QFile::FileModificationTime));
        file.close();
        server.requests.clear();
        server.answer = [](const QByteArray &) { return QByteArray(); };
        Fetcher app(server, folder, 2s);
        QVERIFY(app.fetch());
        QCOMPARE(server.requests.size(), 1);
        QVERIFY(!app.data().tiles.empty() && !app.data().land.empty());
    }

    void newAddressFromASlowServer()
    {
        QTemporaryDir folder;
        TileServer server;
        QVERIFY(Fetcher(server, folder).fetch());
        QFile file(folder.filePath("address"));
        QVERIFY(file.open(QFile::ReadWrite));
        QVERIFY(file.setFileTime(QDateTime::currentDateTime().addDays(-31), QFile::FileModificationTime));
        file.close();
        // The old version is gone, and the new address takes longer than a fifth of the limit.
        server.version = "week2";
        server.answer = [](const QByteArray &path) {
            return path.startsWith("/week1/") ? std::optional("HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\n\r\n"_ba)
                                              : std::nullopt;
        };
        server.addressDelay = 700ms;
        server.requests.clear();
        Fetcher app(server, folder, 2s);
        QVERIFY(app.fetch({12.0854, 46.6943}));
        QCOMPARE(server.count("/planet"), 2);
        QCOMPARE(server.count("/week2/"), app.data().tiles.size());
        // The new address is remembered.
        QElapsedTimer timer;
        timer.start();
        QVERIFY(app.fetch({7.7847, 45.9836}));
        QVERIFY(timer.elapsed() < 400);
        QCOMPARE(server.count("/planet"), 2);
    }

    void writesNothingBeforeTheFirstFetch()
    {
        QTemporaryDir folder;
        TileServer server;
        Fetcher app(server, folder);
        QTest::qWait(50);
        QVERIFY(QDir(folder.path()).isEmpty());
        QVERIFY(app.fetch());
        QVERIFY(!QDir(folder.path()).isEmpty());
    }

    void closesWhileARequestHangs()
    {
        QTemporaryDir folder;
        TileServer server;
        server.answer = [](const QByteArray &) { return QByteArray(); };
        auto tiles = std::make_unique<MapTiles>(server.url("/planet"), server.url("/land"), folder.path(), 10s);
        QSignalSpy ready(tiles.get(), &MapTiles::ready);
        QSignalSpy failed(tiles.get(), &MapTiles::failed);
        tiles->fetch(viewAt(skye));
        QTRY_COMPARE(server.count("/planet"), 1);
        QElapsedTimer timer;
        timer.start();
        tiles.reset();
        QVERIFY(timer.elapsed() < 500);
        QTest::qWait(50);
        QCOMPARE(ready.size() + failed.size(), 0);
    }

    void atMostFourMillionPointsInAll()
    {
        // Points that are parts of their own take the most memory for their bytes. Each tile is
        // within its limits, and all of them are within 20 MB.
        const int points = 350'000;
        const auto tile = layer("poi", {{{}, 1, varint(1 | quint64(points) << 3) + QByteArray(2 * points, 0)}});
        QCOMPARE(readTile(tile, {}).size(), 1);
        QTemporaryDir folder;
        TileServer server;
        server.answer = [&](const QByteArray &path) {
            return path.endsWith(".pbf") ? std::optional(reply(tileType, tile)) : std::nullopt;
        };
        Fetcher app(server, folder);
        QVERIFY(!app.fetch());
        QCOMPARE(app.failed.size(), 1);
    }

    void remembersTheAddress()
    {
        QTemporaryDir folder;
        TileServer server;
        {
            Fetcher app(server, folder);
            QVERIFY(app.fetch());
        }
        // The address changes every week, which would leave the saved tiles unused.
        server.version = "week2";
        server.requests.clear();
        Fetcher app(server, folder);
        QVERIFY(app.fetch());
        QVERIFY(server.requests.isEmpty());

        QFile file(folder.filePath("address"));
        QVERIFY(file.open(QFile::ReadWrite));
        QVERIFY(file.setFileTime(QDateTime::currentDateTime().addDays(-31), QFile::FileModificationTime));
        file.close();
        QVERIFY(app.fetch());
        QCOMPARE(server.count("/planet"), 1);
        QCOMPARE(server.count("/week2/"), app.data().tiles.size());

        // The server dropped the version before the 30 days were over.
        server.version = "week3";
        server.requests.clear();
        server.answer = [](const QByteArray &path) {
            return path.startsWith("/week2/") ? std::optional("HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\n\r\n"_ba)
                                              : std::nullopt;
        };
        QVERIFY(app.fetch({12.0854, 46.6943}));
        QCOMPARE(server.count("/planet"), 1);
        QCOMPARE(server.count("/week3/"), app.data().tiles.size());

        // Past its time and without an answer, the old address still finds the saved tiles.
        QVERIFY(file.open(QFile::ReadWrite));
        QVERIFY(file.setFileTime(QDateTime::currentDateTime().addDays(-31), QFile::FileModificationTime));
        file.close();
        server.answer = [](const QByteArray &) { return "HTTP/1.1 500 No\r\nContent-Length: 0\r\n\r\n"_ba; };
        QVERIFY(app.fetch({12.0854, 46.6943}));
    }

    void sendsNothingPrivate()
    {
        QTemporaryDir folder;
        TileServer server;
        server.answer = [&](const QByteArray &path) {
            return server.good(path).replace("\r\n\r\n", "\r\nSet-Cookie: who=me; Path=/\r\n\r\n");
        };
        Fetcher app(server, folder);
        QVERIFY(app.fetch());
        QVERIFY(app.fetch({12.0854, 46.6943}));
        QVERIFY(server.requests.size() > 30);
        const QRegularExpression address("^GET (/planet|/week1/1[0-4]/\\d+/\\d+\\.pbf|/land/\\d+/\\d+/\\d+\\.webp) HTTP/1.1$");
        for (const auto &request : std::as_const(server.requests)) {
            auto lines = request.split('\n');
            QVERIFY2(address.match(QString::fromUtf8(lines.takeFirst().trimmed())).hasMatch(), request);
            QStringList names;
            for (const auto &line : lines) {
                const auto name = line.first(line.indexOf(':')).toLower();
                const auto value = line.sliced(name.size() + 1).trimmed();
                names += QString::fromUtf8(name);
                if (name == "user-agent")
                    QVERIFY2(QRegularExpression("^ShotView/\\d+\\.\\d+\\.\\d+$").match(QString::fromUtf8(value)).hasMatch(), value);
                if (name == "accept-language")
                    QCOMPARE(value, "*");
            }
            names.sort();
            QCOMPARE(names, (QStringList{"accept-encoding", "accept-language", "connection", "host", "user-agent"}));
        }
    }

    void mapIsTransparent()
    {
        for (const double ratio : {1., 1.5, 2.}) {
            const auto picture = drawMap(landscape(), panelView(), ratio);
            QCOMPARE(picture.size(), (QSizeF(450, 410) * ratio).toSize());
            QCOMPARE(picture.devicePixelRatio(), ratio);
            QCOMPARE(picture.format(), QImage::Format_ARGB32_Premultiplied);
            qsizetype clear = 0;
            for (int y = 0; y < picture.height(); ++y) {
                const auto *line = reinterpret_cast<const QRgb *>(picture.constScanLine(y));
                for (int x = 0; x < picture.width(); ++x) {
                    const int alpha = qAlpha(line[x]);
                    clear += alpha == 0;
                    // White, as strong as its alpha.
                    QCOMPARE(line[x], qRgba(alpha, alpha, alpha, alpha));
                }
            }
            QVERIFY(clear > .6 * picture.width() * picture.height());
            QVERIFY(clear < .95 * picture.width() * picture.height());
        }
    }

    void landAndWater()
    {
        MapData data{panelView()};
        data.land = landOf([](double x, double y) { return qMax(0., 2000 - std::hypot(x, y) / 2); });
        const auto cone = drawMap(data, data.view, 2);
        const double lit = brightness(cone, {130, 154, 60, 60}), shaded = brightness(cone, {210, 234, 60, 60});
        QVERIFY2(shaded > 0 && lit > 3 * shaded, qPrintable(u"%1 %2"_s.arg(lit).arg(shaded)));

        // A lake on the cone, with the place in its middle where four tiles meet.
        const auto lake = feature(MapFeature::Area, "water", "lake", circle({}, 1900));
        data.tiles = {mapTile({0, 0}, {lake})};
        const auto whole = drawMap(data, data.view, 2);
        QVERIFY(alphaAt(whole, {200 - 1900 / 24. + .25, 224}) > 90);
        QCOMPARE(brightness(whole, {180, 204, 40, 40}), 0.);
        QVERIFY(brightness(whole, {130, 154, 140, 140}) > 0);
        QVERIFY(brightness(whole, {125, 100, 70, 40}) > 1);
        // No line where the tiles cut it.
        data.tiles = cutAtTiles(lake);
        QVERIFY(largestDifference(drawMap(data, data.view, 2), whole) <= 3);
        data.view.dot += QPointF(.3, .3);
        const auto shifted = drawMap(data, data.view, 2);
        QCOMPARE(brightness(shifted, {180, 204, 40, 40}), 0.);
    }

    void flatLand()
    {
        MapData data{panelView()};
        QCOMPARE(brightness(drawMap(data, data.view, 2)), 0.); // nothing at all
        for (const double height : {-20., 0., 7.3, 300.}) {
            data.land = landOf([&](double, double) { return height; });
            QCOMPARE(brightness(drawMap(data, data.view, 2)), 0.);
        }
        // The sea floor is no land.
        data.land = landOf([](double x, double y) { return -500 + (x + y) / 50; });
        QCOMPARE(brightness(drawMap(data, data.view, 2)), 0.);
    }

    void staysBesidePhoto_data()
    {
        QTest::addColumn<MapView>("view");
        QTest::newRow("with a camera") << panelView();
        QTest::newRow("city") << panelView(11);
        QTest::newRow("without a camera") << MapView{{}, {450, 716}, {200, 386}, 24 / 1.6};
        QTest::newRow("city without a camera") << MapView{{}, {450, 716}, {200, 386}, 11 / 1.6};
        QTest::newRow("small window") << MapView{{}, {450, 265}, {200, 132}, 24};
    }

    void staysBesidePhoto()
    {
        QFETCH(MapView, view);
        // Roads side by side leave no gap, so the picture shows its fades alone.
        MapData data{view};
        MapFeature roads{MapFeature::Line, "transportation", "motorway", {}, 0, {}};
        for (double y = 0; y <= 1; y += .0005)
            roads.parts.push_back(QPolygonF(QList<QPointF>{{0, y}, {1, y}}));
        data.tiles = {{{13, 0, 0}, {-10000, -10000, 20000, 20000}, {roads}}};
        const auto picture = drawMap(data, view, 2);
        const double width = view.size.width(), height = view.size.height(), middle = height * .5;
        // The left edge is 47 points before the panel.
        QVERIFY(alphaAt(picture, {0, middle}) <= 1);
        QVERIFY(qAbs(alphaAt(picture, {60, middle}) - 128) <= 2);
        QCOMPARE(alphaAt(picture, {200, middle}), 255);
        QVERIFY(qAbs(alphaAt(picture, {width - 60, middle}) - 64) <= 2);
        QVERIFY(qAbs(alphaAt(picture, {width - 1, middle}) - 64) <= 2);
        QVERIFY(alphaAt(picture, {200, 0}) <= 2);
        QVERIFY(alphaAt(picture, {200, height - .5}) <= 2);
        if (height > 400) {
            QVERIFY(qAbs(alphaAt(picture, {200, 65}) - 128) <= 2);
            QVERIFY(qAbs(alphaAt(picture, {200, height - 45}) - 128) <= 2);
        }
    }

    void landWithoutSeams()
    {
        const auto height = [](double x, double y) { return 800 + 300 * std::sin(x / 700) + 300 * std::cos(y / 800); };
        MapData data{panelView()};
        data.land = landOf(height);
        const auto meeting = drawMap(data, data.view, 2);
        data.land = landOf(height, {4000, 4000});
        QVERIFY(brightness(meeting) > 1);
        QVERIFY(largestDifference(drawMap(data, data.view, 2), meeting) <= 2);

        // Where a tile is missing the land just ends, without a cliff.
        data.land = landOf([](double, double) { return 2500; });
        data.land.erase(data.land.begin());
        QCOMPARE(brightness(drawMap(data, data.view, 2)), 0.);
    }

    void wrongHeights()
    {
        for (const float wrong : {float(qQNaN()), float(qInf()), float(-qInf()), 1e30f, -1e30f, 30000.f}) {
            MapData data{panelView()};
            data.land = landOf([](double x, double y) { return 900 + (x + y) / 4; });
            const auto good = drawMap(data, data.view, 2);
            // One wrong height by the place leaves a hole there and nothing else.
            data.land.back().heights[0] = wrong;
            const auto hole = drawMap(data, data.view, 2);
            QCOMPARE(brightness(hole, {199, 223, 3, 3}), 0.);
            QCOMPARE(brightness(hole, {130, 100, 50, 100}), brightness(good, {130, 100, 50, 100}));
            for (auto &land : data.land)
                std::fill(land.heights.begin(), land.heights.end(), wrong);
            QCOMPARE(brightness(drawMap(data, data.view, 2)), 0.);
        }
        MapData data{panelView()};
        data.land = {{{-5000, -5000, 10000, 10000}, {1, 2, 3}}, {{}, {}}};
        QCOMPARE(brightness(drawMap(data, data.view, 2)), 0.);
        // Parts that don't fit together.
        const std::vector<float> high(MapData::landSize * MapData::landSize, 100.f);
        for (const QRectF &other : {QRectF(9.6, 0, 1, 1), QRectF(0, 9.6, 1, 1), QRectF(-4, -4, 1, 1)}) {
            data.land = {{other, high}, {{0, 0, 10, 10}, high}};
            QCOMPARE(brightness(drawMap(data, data.view, 2)), 0.);
        }

        data = landscape();
        for (const MapView &view : {MapView{{}, {}, {}, 24}, MapView{{}, {450, 410}, {}, 0}, MapView{{}, {450, 410}, {}, qInf()},
                                    MapView{{}, {450, 410}, {}, 1e-9}, MapView{{}, {450, 410}, {}, qQNaN()},
                                    MapView{{}, {qQNaN(), 410}, {}, 24}, MapView{{}, {1e9, 1e9}, {}, 24}})
            QVERIFY(drawMap(data, view, 2).isNull());
        QVERIFY(drawMap(data, data.view, 0).isNull());
    }

    void wrongShapes()
    {
        MapData data{panelView()};
        QPolygonF far(QList<QPointF>{{-1e15, 3}, {1e15, 5}, {2e9, -1e15}});
        data.tiles = {mapTile({0, 0}, {{MapFeature::Line, "transportation", "motorway", {}, 0, {far, {}}},
                                       {MapFeature::Area, "water", "ocean", {}, 0, {far, {}, QPolygonF(QList<QPointF>{{.1, .1}})}},
                                       {MapFeature::Area, "landcover", "ice", {}, 0, {far}}})};
        QCOMPARE(brightness(drawMap(data, data.view, 2)), 0.);
    }

    void roadsAndRivers()
    {
        // One line down through the place, at double resolution.
        const auto draw = [](const QString &layer, const QString &kind, double metersPerPoint = 24, int zoom = 13) {
            MapData data{panelView(metersPerPoint)};
            data.tiles = {mapTile({0, 0}, {feature(MapFeature::Line, layer, kind, {{0, -3000}, {0, 3000}})}, zoom)};
            return brightness(drawMap(data, data.view, 2), {190, 200, 20, 20}) / 255 * 20; // width x opacity
        };
        const auto isAbout = [](double found, double wanted) { return qAbs(found - wanted) < .1 * wanted; };
        QVERIFY(isAbout(draw("transportation", "motorway"), 2.4));
        QVERIFY(isAbout(draw("transportation", "trunk_construction"), 2.4));
        QVERIFY(isAbout(draw("transportation", "primary"), 2.2));
        QVERIFY(isAbout(draw("transportation", "primary", 11), 1.9));
        QVERIFY(isAbout(draw("transportation", "secondary"), 1.5 * .9));
        QVERIFY(isAbout(draw("transportation", "tertiary"), 1.1 * .75));
        QVERIFY(isAbout(draw("transportation", "minor"), .9 * .6));
        QVERIFY(isAbout(draw("transportation", "minor", 11), .7 * .42));
        QVERIFY(isAbout(draw("transportation", "path"), .5 * .3));
        QCOMPARE(draw("transportation", "path", 11), 0.);
        QCOMPARE(draw("transportation", "path", 11 / 1.6), 0.);
        QCOMPARE(draw("transportation", "ferry"), 0.);
        QCOMPARE(draw("transportation", "rail"), 0.);
        QVERIFY(isAbout(draw("waterway", "river"), .3));
        QVERIFY(isAbout(draw("waterway", "canal"), .3));
        QCOMPARE(draw("waterway", "stream"), 0.);
        QCOMPARE(draw("park", "national_park"), 0.);
        // A ramp is lighter than the road it leads to.
        const auto ramp = [](const QString &kind) {
            MapData data{panelView(11)};
            auto road = feature(MapFeature::Line, "transportation", kind, {{0, -3000}, {0, 3000}});
            road.ramp = true;
            data.tiles = {mapTile({0, 0}, {road})};
            return brightness(drawMap(data, data.view, 2), {190, 200, 20, 20}) / 255 * 20;
        };
        QVERIFY(isAbout(ramp("motorway"), 1.1 * .75));
        QVERIFY(isAbout(ramp("secondary"), 1.1 * .75));
        QVERIFY(isAbout(ramp("minor"), .7 * .42));
        // These only bring more names.
        QCOMPARE(draw("transportation", "motorway", 24, 14), 0.);
    }

    void roadsMeetingInTwoTiles()
    {
        // A road that two tiles hold both is no brighter there.
        const auto road = feature(MapFeature::Line, "transportation", "minor", {{0, -3000}, {0, 3000}});
        MapData data{panelView()};
        data.tiles = {mapTile({0, 0}, {road})};
        const int once = alphaAt(drawMap(data, data.view, 2), {200, 200});
        QVERIFY(once > 100);
        data.tiles = {mapTile({0, 0}, {road}), mapTile({0, 0}, {road})};
        const int twice = alphaAt(drawMap(data, data.view, 2), {200, 200});
        QVERIFY2(twice <= qRound(.6 * 255), qPrintable(u"%1 %2"_s.arg(twice).arg(once)));
    }

    void glaciers()
    {
        MapData data{panelView()};
        data.tiles = {mapTile({0, 0}, {feature(MapFeature::Area, "landcover", "ice", QPolygonF(QRectF(-1200, -1200, 2400, 2400)))})};
        const auto picture = drawMap(data, data.view, 2);
        QCOMPARE(brightness(picture, {160, 184, 80, 80}), 0.);
        // Its upper edge is a line with gaps.
        int drawn = 0, gaps = 0;
        for (int x = 320; x < 480; ++x) {
            int most = 0;
            for (int y = 340; y < 356; ++y)
                most = qMax(most, qAlpha(picture.pixel(x, y)));
            drawn += most > 120;
            gaps += most < 10;
        }
        QVERIFY2(drawn > 50 && gaps > 50, qPrintable(u"%1 %2"_s.arg(drawn).arg(gaps)));
    }

    void sameAtEveryPixelRatio()
    {
        const auto data = landscape();
        const double fine = brightness(drawMap(data, data.view, 2));
        QVERIFY(fine > 3);
        for (const double ratio : {1., 1.5, 3.}) {
            const double other = brightness(drawMap(data, data.view, ratio));
            QVERIFY2(qAbs(other - fine) < .15 * fine, qPrintable(u"%1: %2, not %3"_s.arg(ratio).arg(other).arg(fine)));
        }
    }

    void sameLinesCloser()
    {
        // Without a camera the map comes closer: the same height lines, further apart.
        MapData data{panelView()};
        data.land = landOf([](double x, double) { return 1000 + x / 4; });
        const auto apart = [&](double metersPerPoint) {
            const auto picture = drawMap(data, panelView(metersPerPoint), 2);
            QList<int> lines;
            for (int x = 250; x < 650; ++x) {
                const int here = qAlpha(picture.pixel(x, 400));
                if (here > qAlpha(picture.pixel(x - 1, 400)) && here >= qAlpha(picture.pixel(x + 1, 400)))
                    lines += x;
            }
            return lines.size() < 3 ? 0. : double(lines.last() - lines.first()) / (lines.size() - 1);
        };
        // 25 m up are 100 m to the east.
        QVERIFY(qAbs(apart(24) - 100 / 24. * 2) < .2);
        QVERIFY(qAbs(apart(24 / 1.6) - 100 / 15. * 2) < .3);
    }

    void drawsQuickly()
    {
        // Hills, water and the streets of a large city, 80 m apart, from a tile's corner to the other.
        auto data = landscape();
        for (const QPoint &at : {QPoint(-1, -1), QPoint(0, -1), QPoint(-1, 0), QPoint(0, 0)}) {
            std::vector<MapFeature> streets;
            for (int i = 0; i < 50; ++i) {
                const double away = (i + .5) / 50;
                for (int block = 0; block < 50; ++block) {
                    const double from = block / 50., to = from + 1 / 50.;
                    streets.push_back({MapFeature::Line, "transportation", "minor", {}, 0,
                                       {QPolygonF(QList<QPointF>{{from, away}, {to, away}})}});
                    streets.push_back({MapFeature::Line, "transportation", "minor", {}, 0,
                                       {QPolygonF(QList<QPointF>{{away, from}, {away, to}})}});
                }
            }
            data.tiles.push_back(mapTile(at, streets));
        }
        const MapView view{{}, {435, 436}, {217, 218}, 24};
        qint64 best = std::numeric_limits<qint64>::max();
        QImage picture;
        for (int run = 0; run < 3; ++run) {
            QElapsedTimer timer;
            timer.start();
            picture = drawMap(data, view, 2);
            best = qMin(best, timer.elapsed());
        }
        QVERIFY2(best < 150, qPrintable(u"%1 ms"_s.arg(best)));
        // Nothing was left out: the last streets, in the south-east, are there too.
        QVERIFY(brightness(picture, {375, 218, 10, 60}) > 5);
    }

    void tooMuchToDraw_data()
    {
        QTest::addColumn<MapFeature::Shape>("shape");
        QTest::addColumn<QString>("layer");
        QTest::addColumn<QString>("kind");
        QTest::addColumn<int>("features");
        QTest::addColumn<int>("parts");
        QTest::addColumn<int>("points");
        QTest::addColumn<double>("reach"); // from point to point, as a part of the tile
        QTest::newRow("water rings") << MapFeature::Area << "water" << "lake" << 5000 << 1 << 4 << 1.;
        QTest::newRow("rings of one water") << MapFeature::Area << "water" << "lake" << 1 << 20000 << 4 << 1.;
        QTest::newRow("ponds") << MapFeature::Area << "water" << "lake" << 300000 << 1 << 4 << .002;
        QTest::newRow("tangled water") << MapFeature::Area << "water" << "lake" << 1 << 1 << 500000 << 1.;
        QTest::newRow("ice") << MapFeature::Area << "landcover" << "ice" << 5000 << 1 << 4 << 1.;
        QTest::newRow("motorways") << MapFeature::Line << "transportation" << "motorway" << 20000 << 1 << 2 << 1.;
        QTest::newRow("tangled motorway") << MapFeature::Line << "transportation" << "motorway" << 1 << 1 << 500000 << 1.;
        QTest::newRow("smaller tangles") << MapFeature::Line << "transportation" << "motorway" << 100 << 1 << 300 << 1.;
        QTest::newRow("tiny steps") << MapFeature::Line << "transportation" << "motorway" << 1 << 1 << 2000000 << 1e-5;
        QTest::newRow("short steps") << MapFeature::Line << "transportation" << "motorway" << 1 << 1 << 2000000 << .002;
        QTest::newRow("tiny roads") << MapFeature::Line << "transportation" << "motorway" << 1 << 600000 << 2 << 1e-4;
        QTest::newRow("many small roads") << MapFeature::Line << "transportation" << "path" << 600000 << 1 << 2 << .002;
        QTest::newRow("long class") << MapFeature::Line << "transportation" << QString(1000, u'm') << 600000 << 1 << 2 << 1e-4;
    }

    void tooMuchToDraw()
    {
        QFETCH(MapFeature::Shape, shape);
        QFETCH(QString, layer);
        QFETCH(QString, kind);
        QFETCH(int, features);
        QFETCH(int, parts);
        QFETCH(int, points);
        QFETCH(double, reach);
        QRandomGenerator random(7);
        const auto anywhere = [&] { return QPointF(random.generateDouble(), random.generateDouble()); };
        std::vector<MapFeature> made;
        for (int i = 0; i < features; ++i) {
            MapFeature one{shape, layer, kind, {}, 0, {}};
            for (int j = 0; j < parts; ++j) {
                QPolygonF part{anywhere()};
                while (part.size() < points) {
                    auto next = part.constLast() + (anywhere() - QPointF(.5, .5)) * 2 * reach;
                    part += QPointF(qBound(0., next.x(), 1.), qBound(0., next.y(), 1.));
                }
                one.parts.push_back(part);
            }
            made.push_back(std::move(one));
        }
        const MapView view{{}, {435, 436}, {217, 218}, 24};
        MapData data{view};
        data.tiles = {{{13, 0, 0}, {-5200, -5200, 10400, 10400}, std::move(made)}};
        QElapsedTimer timer;
        timer.start();
        drawMap(data, view, 2);
        const auto took = timer.elapsed();
        qInfo("%lld ms", took);
        QVERIFY(took < 1500);
    }

    void placeName_data()
    {
        QTest::addColumn<QList<Named>>("names");
        QTest::addColumn<QString>("sea");
        QTest::addColumn<QString>("expected");
        // Real names and distances.
        QTest::newRow("Skye") << QList<Named>{{"poi", "attraction", "Quiraing Vista", {61, -9}},
            {"place", "hamlet", "Sartle", {1935, 43}}, {"place", "village", "Flodigarry", {2328, -3713}},
            {"mountain_peak", "cliff", "The Shark Fin", {20, -10}}, {"mountain_peak", "peak", "Cleat", {733, 977}, 336}}
            << "" << "Quiraing Vista";
        QTest::newRow("Braies") << QList<Named>{{"water_name", "lake", "Pragser Wildsee", {34, -47}},
            {"poi", "attraction", u"Großer Apostel"_s, {516, -186}}, {"place", "hamlet", "Oberhaus", {938, -1977}}}
            << "" << "Pragser Wildsee";
        QTest::newRow("Yosemite") << QList<Named>{{"place", "hamlet", "Yosemite Lodge", {-513, -251}},
            {"place", "village", "Yosemite Village", {538, -688}}, {"poi", "attraction", "Lower Yosemite Fall View", {-286, -423}}}
            << "" << "Yosemite Village";
        QTest::newRow("San Francisco") << QList<Named>{{"place", "city", "San Francisco", {-2, 7}},
            {"place", "neighbourhood", "Union Square", {30, 54}}, {"place", "quarter", "Tenderloin", {-571, 418}},
            {"water_name", "lake", "San Francisco Fountain", {37, -98}}} << "" << "Union Square";
        QTest::newRow("Oia") << QList<Named>{{"place", "village", "Oia", {38, -46}},
            {"poi", "attraction", "Blue Dome", {7, 5}}, {"place", "hamlet", "Armenioi", {49, 13}}} << "" << "Oia";
        QTest::newRow("Reine") << QList<Named>{{"poi", "attraction", "Hanna Mathilde", {-37, -81}},
            {"place", "village", "Reine", {-10, 115}}} << "" << "Reine";
        QTest::newRow("Gornergrat") << QList<Named>{{"mountain_peak", "peak", "Gornergrat", {22, 29}, 3135},
            {"poi", "attraction", "Golden Spot", {-225, -20}}, {"place", "hamlet", "Bord", {-1342, -3115}}}
            << "" << "Gornergrat";
        QTest::newRow("Uluru") << QList<Named>{{"mountain_peak", "peak", "Uluru", {2, -16}, 863},
            {"place", "village", "Mutitjulu", {3196, 456}}} << "" << "Uluru";
        QTest::newRow("open sea") << QList<Named>{} << "Inner Seas" << "Inner Seas";
        QTest::newRow("nothing") << QList<Named>{{"place", "hamlet", "Sartle", {20, 0}},
            {"poi", "restaurant", u"Café"_s, {5, 5}}, {"place", "town", "Far", {1400, 800}}} << "" << "";
        QTest::newRow("only a city") << QList<Named>{{"place", "city", "Venice", {100, 0}}} << "" << "Venice";
        QTest::newRow("name of spaces") << QList<Named>{{"place", "town", " \n\t", {1, 0}},
            {"place", "town", u" Old\n Town\u202e "_s, {9, 0}}} << "" << "Old Town";
    }

    void placeName()
    {
        QFETCH(QList<Named>, names);
        QFETCH(QString, sea);
        QFETCH(QString, expected);
        const auto chosen = chooseNames(withNames(names), panelView(), sea, measured);
        QVERIFY(!chosen.empty());
        QCOMPARE(chosen.front().text, expected);
        QCOMPARE(chosen.front().kind, MapName::Place);
        QCOMPARE(chosen.front().at, panelView().dot);
        QCOMPARE(touching(chosen), QString());
    }

    void parkAroundThePhoto()
    {
        auto park = feature(MapFeature::Area, "park", "national_park", circle({}, 3000));
        park.name = "Yosemite National Park";
        MapData data{panelView()};
        data.tiles = {mapTile({0, 0}, {park})};
        QCOMPARE(chooseNames(data, data.view, "Sea", measured).front().text.simplified(), "Yosemite National Park");
        // The photo lies in a hole of it.
        data.tiles[0].features[0].parts.push_back(feature(MapFeature::Area, "", "", circle({}, 900)).parts[0]);
        QCOMPARE(chooseNames(data, data.view, "Sea", measured).front().text, "Sea");
    }

    void namesAround()
    {
        // Each comes in two tiles, as at their borders.
        QList<Named> names{{"poi", "attraction", "Quiraing Vista", {61, -9}},
            {"poi", "viewpoint", "Best view point", {-1500, 0}}, {"place", "hamlet", "Sartle", {1935, 43}},
            {"place", "village", "Flodigarry", {1900, -3200}}, {"place", "village", "Kilmaluag", {-900, -3800}},
            {"place", "village", "Staffin", {2400, -900}}, {"place", "village", "Uig", {-3000, 2000}},
            {"mountain_peak", "peak", "Cleat", {733, 977}, 336}, {"mountain_peak", "peak", "Meall na Suiramach", {500, -1500}, 543},
            {"mountain_peak", "peak", "Bioda Buidhe", {41, 1900}, 466}, {"mountain_peak", "peak", "No height", {-2000, -900}}};
        QLocale::setDefault(QLocale(QLocale::English, QLocale::Germany));
        const auto reset = qScopeGuard([] { QLocale::setDefault(QLocale::c()); });
        const auto chosen = chooseNames(withNames(names + names), panelView(), {}, measured);
        QCOMPARE(texts(chosen), QStringList({"Quiraing Vista", "Staffin", "Uig", "Flodigarry",
                                             "Meall na Suiramach 543 m", "Bioda Buidhe 466 m"}));
        QCOMPARE(touching(chosen), QString());
        QCOMPARE(chosen[4].at, panelView().dot + QPointF(500, -1500) / 24);

        // In a town its districts, but not the city and the villages around it.
        names = {{"place", "city", "San Francisco", {1000, 1000}}, {"place", "quarter", "Chinatown", {99, -701}},
                 {"place", "neighbourhood", "Union Square", {30, 54}}, {"place", "village", "Village", {-900, 900}}};
        QCOMPARE(texts(chooseNames(withNames(names), panelView(11), {}, measured)),
                 QStringList({"Union Square", "Chinatown"}));
    }

    void peakHeights_data()
    {
        QTest::addColumn<QLocale>("locale");
        QTest::addColumn<QString>("expected");
        QTest::newRow("Germany") << QLocale(QLocale::German, QLocale::Germany) << "3.135 m";
        QTest::newRow("United States") << QLocale(QLocale::English, QLocale::UnitedStates) << "10,285 ft";
        QTest::newRow("Scotland") << QLocale(QLocale::English, QLocale::UnitedKingdom) << "3,135 m";
    }

    void peakHeights()
    {
        QFETCH(QLocale, locale);
        QFETCH(QString, expected);
        QLocale::setDefault(locale);
        const auto reset = qScopeGuard([] { QLocale::setDefault(QLocale::c()); });
        const auto chosen = chooseNames(withNames({{"mountain_peak", "peak", "Gornergrat", {1000, -1000}, 3135}}),
                                        panelView(), {}, measured);
        QCOMPARE(chosen.size(), 2u);
        QCOMPARE(chosen[1].height, expected);
    }

    void namesKeepApart()
    {
        const auto check = [](const QList<Named> &names, size_t atLeast) {
            const auto chosen = chooseNames(withNames(names), panelView(), {}, measured);
            QCOMPARE(touching(chosen), QString());
            QVERIFY2(chosen.size() >= atLeast, qPrintable(texts(chosen).join(u'|')));
        };
        // In one spot, which has room for one.
        QList<Named> crowd;
        for (int i = 0; i < 200; ++i) {
            crowd += {i % 2 ? "place" : "mountain_peak", i % 2 ? "village" : "peak", u"Name %1"_s.arg(i), {500, -2000}, i};
        }
        check(crowd, 2);
        const QString sixty = "Llanfairpwllgwyngyllgogerychwyrndrobwllllantysiliogogogoch-un";
        for (const QString &name : {u"ইসলামপুর শাখারি বাজার"_s, u"إسطنبول القديمة على البحر"_s, sixty})
            check({{"place", "village", name, {10, 10}}, {"place", "village", name, {900, -1500}},
                   {"place", "village", u"কক্সবাজার"_s, {-1200, 1500}}, {"mountain_peak", "peak", u"جبل"_s, {1400, 2000}, 900}}, 3);
        // At the photo's place and at each end of the map.
        for (const QPointF &at : {QPointF(0, 0), QPointF(-3600, 0), QPointF(4400, 0), QPointF(0, -4700), QPointF(0, 4400)})
            check({{"mountain_peak", "peak", "Meall na Suiramach", at, 543}, {"poi", "attraction", "Quiraing", {5, 5}}}, 1);
    }

    void leftOfItsPoint()
    {
        const auto chosen = chooseNames(withNames({{"place", "village", "Flodigarry", {3600, -2400}},
                                                   {"place", "village", "Uig", {-2400, -2400}}}), panelView(), {}, measured);
        QVERIFY(find(chosen, "Flodigarry") && find(chosen, "Flodigarry")->left);
        QVERIFY(find(chosen, "Uig") && !find(chosen, "Uig")->left);
    }

    void longPlaceName_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<QString>("expected");
        QTest::newRow("fits") << "Mather Point" << "Mather Point";
        QTest::newRow("two lines") << "Mather Point Amphitheatre" << "Mather Point\nAmphitheatre";
        QTest::newRow("no spaces") << u"東京都新宿区西新宿二丁目八番一号東京"_s << u"東京都新宿区西新宿\n二丁目八番一号東京"_s;
        QTest::newRow("too long") << "Shore of the Lake of the Woods and the Hills of the North"
                                  << u"Shore of the\nLake of the Woo…"_s;
    }

    void longPlaceName()
    {
        QFETCH(QString, name);
        QFETCH(QString, expected);
        const auto chosen = chooseNames(withNames({{"poi", "attraction", name, {1, 1}}}), panelView(), {}, measured);
        QCOMPARE(chosen.front().text, expected);
        QCOMPARE(touching(chosen), QString());
    }

    void ponds()
    {
        QList<Named> names;
        std::vector<MapFeature> water;
        for (int i = 0; i < 20; ++i) {
            const QPointF at(600 + i % 5 * 600, 500 + i / 5 * 700);
            names += {"water_name", "lake", "Pond", at};
            water.push_back(feature(MapFeature::Area, "water", "lake", circle(at, 7 * 24)));
        }
        auto data = withNames(names);
        data.tiles.push_back(mapTile({0, 0}, water));
        QCOMPARE(texts(chooseNames(data, panelView(), {}, measured)), QStringList{""});
        // One that is large enough has its name.
        data.tiles.push_back(mapTile({0, 0}, {feature(MapFeature::Area, "water", "lake", circle({1800, 1200}, 9 * 24))}));
        const auto chosen = chooseNames(data, panelView(), {}, measured);
        QCOMPARE(texts(chosen), QStringList({"", "Pond"}));
        QVERIFY(QLineF(chosen[1].at, panelView().dot + QPointF(1800, 1200) / 24).length() < 3);
    }

    void namesOnWater()
    {
        // The sea in the east with a road over it, and the middle of a bay near the shore.
        auto data = withNames({{"water_name", "bay", "Staffin Bay", {1500, -2000}}});
        for (const QPoint &at : {QPoint(0, -1), QPoint(0, 0)}) {
            data.tiles.push_back(mapTile(at, {
                feature(MapFeature::Area, "water", "ocean", QPolygonF(QRectF(1200, at.y() * tileSide, 2800, tileSide)), at),
                feature(MapFeature::Line, "transportation", "primary", {{1200, -2200}, {4000, -2200}}, at)}));
        }
        auto view = panelView();
        view.place = {91.5, 21}; // in the Bay of Bengal
        const auto chosen = chooseNames(data, view, "Bay of Bengal", measured);
        // At the place, so not once more on the water.
        QCOMPARE(texts(chosen), QStringList({"Bay of Bengal", "Staffin Bay"}));
        const auto area = areaOf(chosen[1]);
        const double shore = panelView().dot.x() + 1200 / 24., road = panelView().dot.y() - 2200 / 24.;
        QVERIFY(area.left() > shore && (area.top() > road || area.bottom() < road));

        // The photo has a name of its own: now the sea's stands on the water.
        data.tiles.push_back(withNames({{"place", "village", "Reine", {1, 1}}}).tiles[0]);
        const auto both = chooseNames(data, view, "Bay of Bengal", measured);
        QCOMPARE(texts(both), QStringList({"Reine", "Bay of Bengal", "Staffin Bay"}));
        QVERIFY(areaOf(both[1]).left() > shore);
        QCOMPARE(touching(both), QString());
    }

    void seaOffTheCoast()
    {
        // The photo stands on land, so the sea is looked up where its name stands.
        MapData data{{{91.97, 21.4272}, {450, 410}, {200, 224}, 24}};
        data.tiles = {mapTile({-1, 0}, {feature(MapFeature::Area, "water", "ocean",
                                                QPolygonF(QRectF(-4000, 0, 3000, 4000)), {-1, 0})})};
        QCOMPARE(texts(chooseNames(data, data.view, {}, measured)), QStringList({"", "Bay of Bengal"}));
        // Closer, the table has only land there, but the sea a little further out.
        data.view.metersPerPoint = 11 / 1.6;
        data.tiles = {mapTile({-1, 0}, {feature(MapFeature::Area, "water", "ocean",
                                                QPolygonF(QRectF(-4000, 0, 3800, 4000)), {-1, 0})})};
        QCOMPARE(texts(chooseNames(data, data.view, {}, measured)), QStringList({"", "Bay of Bengal"}));
        // Near another sea than the photo's.
        data.view = {{13.0890, 67.9335}, {450, 410}, {200, 224}, 24};
        data.tiles = {mapTile({0, 0}, {feature(MapFeature::Area, "water", "ocean", QPolygonF(QRectF(0, 0, 4000, 4000)))})};
        QCOMPARE(texts(chooseNames(data, data.view, "Norwegian Sea", measured)), QStringList({"Norwegian Sea", "Vestfjorden"}));
        // A lake near the coast is no sea.
        data.tiles[0].features[0].kind = "lake";
        QCOMPARE(texts(chooseNames(data, data.view, {}, measured)), QStringList{""});
        data.tiles[0].features[0].kind = "ocean";
        data.view.place = {12.0854, 46.6943};
        QCOMPARE(texts(chooseNames(data, data.view, {}, measured)), QStringList{""});
    }

    void riverNames()
    {
        auto river = feature(MapFeature::Line, "waterway", "river", {{-3000, 1500}, {3000, 1500}});
        river.name = "Buriganga River";
        auto stream = feature(MapFeature::Line, "waterway", "stream", {{-3000, -1500}, {3000, -1500}});
        stream.name = "Pipe Creek";
        auto stub = feature(MapFeature::Line, "waterway", "canal", {{0, 2500}, {1500, 2500}});
        stub.name = "Outlet";
        MapData data{panelView()};
        // Wide only in the east.
        data.tiles = {mapTile({0, 0}, {river, stream, stub, feature(MapFeature::Area, "water", "river",
                                                               QPolygonF(QRectF(500, 1100, 3000, 800)))})};
        const auto chosen = chooseNames(data, panelView(), {}, measured);
        QCOMPARE(texts(chosen), QStringList({"", "Buriganga River"}));
        QVERIFY(areaOf(chosen[1]).left() > 200 + 500 / 24. && qAbs(chosen[1].at.y() - 224 - 1500 / 24.) < 1);
    }

    void scale()
    {
        QCOMPARE(metersPerPoint(withNames({}), false), 24.);
        QCOMPARE(metersPerPoint(withNames({}), true), 15.);
        for (const QString kind : {"city", "town", "suburb", "quarter", "neighbourhood"}) {
            QCOMPARE(metersPerPoint(withNames({{"place", kind, "Near", {1000, 1100}}}), false), 11.);
            QCOMPARE(metersPerPoint(withNames({{"place", kind, "Far", {1100, 1100}}}), false), 24.);
        }
        QCOMPARE(metersPerPoint(withNames({{"place", "city", "Near", {0, 0}}}), true), 11 / 1.6);
        for (const QString kind : {"village", "hamlet"})
            QCOMPARE(metersPerPoint(withNames({{"place", kind, "Near", {0, 0}}}), false), 24.);
    }

    void tooManyNames_data()
    {
        QTest::addColumn<QString>("layer");
        QTest::addColumn<QString>("kind");
        QTest::addColumn<int>("letters");
        QTest::addColumn<int>("points");
        QTest::newRow("villages") << "place" << "village" << 10 << 1;
        QTest::newRow("peaks") << "mountain_peak" << "peak" << 10 << 1;
        QTest::newRow("lakes") << "water_name" << "lake" << 10 << 1;
        QTest::newRow("rivers") << "waterway" << "river" << 10 << 20;
        QTest::newRow("long names") << "place" << "village" << 1000 << 1;
    }

    void tooManyNames()
    {
        QFETCH(QString, layer);
        QFETCH(QString, kind);
        QFETCH(int, letters);
        QFETCH(int, points);
        QRandomGenerator random(7);
        std::vector<MapFeature> made{feature(MapFeature::Area, "water", "lake", QPolygonF(QRectF(0, 0, 4000, 2000)))};
        for (int i = 0; i < 100'000; ++i) {
            MapFeature one{points > 1 ? MapFeature::Line : MapFeature::Point, layer, kind,
                           QString::number(i).rightJustified(letters, u'x'), i % 5000, {QPolygonF()}};
            while (one.parts[0].size() < points)
                one.parts[0] += QPointF(random.generateDouble(), random.generateDouble());
            made.push_back(std::move(one));
        }
        MapData data{panelView()};
        data.tiles = {{{13, 0, 0}, {-5200, -5200, 10400, 10400}, std::move(made)}};
        int asked = 0;
        QElapsedTimer timer;
        timer.start();
        const auto chosen = chooseNames(data, data.view, {}, [&](const QString &text, MapName::Kind of) {
            ++asked;
            return measured(text, of);
        });
        const auto took = timer.elapsed();
        qInfo("%lld ms, %d measured", took, asked);
        QCOMPARE(touching(chosen), QString());
        QVERIFY(took < 1000);
        QVERIFY(asked < 1000);
    }

    void wrongPlaces()
    {
        auto data = withNames({{"place", "village", "Nowhere", {}}, {"mountain_peak", "peak", "Far", {}, 9}});
        data.tiles[0].features[0].parts = {{{qQNaN(), 0}}};
        data.tiles[1].features[0].parts = {{{1e300, 0}}};
        data.tiles.push_back(mapTile({0, 0}, {{MapFeature::Point, "place", "village", "Empty"},
                                              {MapFeature::Point, "place", "village", "No point", 0, {{}}}}));
        QCOMPARE(texts(chooseNames(data, panelView(), {}, measured)), QStringList{""});
        for (const QSizeF &size : {QSizeF(), QSizeF(5, 5), QSizeF(1e9, 1e9)})
            QCOMPARE(chooseNames(data, {{}, size, {2, 2}, 24}, "Sea", measured).size(), 1u);
        QCOMPARE(chooseNames(data, {{}, {450, 410}, {200, 224}, 0}, "Sea", measured).size(), 1u);
    }
};

QTEST_GUILESS_MAIN(MapTest)
#include "tst_map.moc"
