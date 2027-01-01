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
#include <QtEndian>
#include <QtTest>

#include <functional>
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
                    socket->write(given ? *given : good(path));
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
        QTest::newRow("harbor of Reine") << QPointF(13.0906, 67.9324) << "Nordland, Norway" << "";
        QTest::newRow("off the Golden Gate") << QPointF(-122.6, 37.75) << "" << "Pacific Ocean";
        // Natural Earth gives these only the country they belong to, not a unit of it.
        QTest::newRow("Amsterdam") << QPointF(4.9041, 52.3676) << "North Holland, Netherlands" << "";
        QTest::newRow("Seville") << QPointF(-5.9845, 37.3891) << "Seville, Spain" << "";
        QTest::newRow("name said once") << QPointF(7.42, 43.735) << "Monaco" << "";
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
        QTest::newRow("cut") << reply("image/webp", landTile().chopped(200));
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
            QVERIFY(timer.elapsed() >= 290 && timer.elapsed() < 1500);
        }
        // Land that never comes doesn't cost the map.
        QTemporaryDir other;
        silent = "/land/";
        Fetcher app(server, other, 300ms);
        QVERIFY(app.fetch());
        QVERIFY(app.data().land.empty() && !app.data().tiles.empty());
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
};

QTEST_GUILESS_MAIN(MapTest)
#include "tst_map.moc"
