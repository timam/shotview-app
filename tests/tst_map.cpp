#include "map/regions.h"
#include "map/vectortile.h"

#include <QElapsedTimer>
#include <QFile>
#include <QRandomGenerator>
#include <QtEndian>
#include <QtTest>

// A small Mapbox Vector Tile writer, so the tests need no downloaded tiles.
using namespace Qt::StringLiterals;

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
};

QTEST_GUILESS_MAIN(MapTest)
#include "tst_map.moc"
