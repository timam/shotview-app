#include "map/vectortile.h"

#include <QVariant>
#include <QtEndian>

#include <algorithm>

// The format is Mapbox Vector Tile 2.1, a protobuf message. Nothing is allocated from a count in the
// data: lists grow only as far as bytes are there to fill them.
namespace {
constexpr qsizetype maxBytes = 5 * 1024 * 1024;
constexpr qsizetype maxPoints = 2'000'000;
constexpr qsizetype maxText = 1000; // bytes; a longer name is no name

struct Field {
    quint64 tag = 0; // the field's number and wire type, as written
    quint64 value = 0;
    QByteArrayView bytes;
};

constexpr quint64 number(int field) { return field << 3; }
constexpr quint64 double64(int field) { return field << 3 | 1; }
constexpr quint64 block(int field) { return field << 3 | 2; }
constexpr quint64 float32(int field) { return field << 3 | 5; }

// Reads a protobuf message from the front. Damage empties it and stays.
struct Reader {
    QByteArrayView rest;
    bool damaged = false;

    void damage()
    {
        damaged = true;
        rest = {};
    }

    quint64 varint()
    {
        quint64 value = 0;
        for (int shift = 0; shift < 64 && !rest.isEmpty(); shift += 7) {
            const auto byte = quint8(rest.front());
            rest = rest.sliced(1);
            value |= quint64(byte & 0x7f) << shift;
            if (byte < 0x80)
                return value;
        }
        damage();
        return 0;
    }

    QByteArrayView take(quint64 length)
    {
        if (length > quint64(rest.size())) {
            damage();
            return {};
        }
        const auto taken = rest.first(qsizetype(length));
        rest = rest.sliced(qsizetype(length));
        return taken;
    }

    // False at the end and on damage.
    bool next(Field &field)
    {
        if (rest.isEmpty())
            return false;
        field = {varint()};
        switch (field.tag & 7) {
        case 0: field.value = varint(); break;
        case 1: field.bytes = take(8); break;
        case 2: field.bytes = take(varint()); break;
        case 5: field.bytes = take(4); break;
        default: damage();
        }
        return !damaged;
    }
};

qint64 unzigzag(quint64 value)
{
    return qint64(value >> 1) ^ -qint64(value & 1);
}

// Strings and numbers; anything else, a bool too, stays invalid.
bool readValue(QByteArrayView bytes, QVariant &value)
{
    Reader reader{bytes};
    for (Field field; reader.next(field);) {
        switch (field.tag) {
        case block(1):
            if (field.bytes.size() <= maxText)
                value = QString::fromUtf8(field.bytes);
            break;
        case float32(2): value = qFromLittleEndian<float>(field.bytes.data()); break;
        case double64(3): value = qFromLittleEndian<double>(field.bytes.data()); break;
        case number(4): value = qlonglong(field.value); break;
        case number(5): value = qulonglong(field.value); break;
        case number(6): value = qlonglong(unzigzag(field.value)); break;
        }
    }
    return !reader.damaged;
}

// Moves, lines and closes, in steps from the point before.
bool readGeometry(QByteArrayView bytes, int extent, qsizetype &pointsLeft, std::vector<QPolygonF> &parts)
{
    Reader reader{bytes};
    qint64 x = 0, y = 0;
    while (!reader.rest.isEmpty()) {
        const quint64 command = reader.varint();
        const int id = command & 7;
        const quint64 count = command >> 3;
        if (id == 7) { // close the ring
            if (count != 1 || parts.empty() || --pointsLeft < 0)
                return false;
            parts.back().append(parts.back().constFirst());
            continue;
        }
        if (id != 1 && id != 2)
            return false;
        // The count is only believed as far as there are points to read.
        for (quint64 i = 0; i < count; ++i) {
            const quint64 dx = reader.varint(), dy = reader.varint();
            if (reader.damaged || dx > 0xffffffff || dy > 0xffffffff || --pointsLeft < 0)
                return false;
            x += unzigzag(dx);
            y += unzigzag(dy);
            if (id == 1)
                parts.emplace_back();
            else if (parts.empty())
                return false;
            parts.back().append(QPointF(double(x) / extent, double(y) / extent));
        }
    }
    return !reader.damaged;
}

// nameKeys holds the keys a name may have, the best first.
bool readLayer(QByteArrayView bytes, const QList<QByteArray> &nameKeys, qsizetype &pointsLeft,
               std::vector<MapFeature> &features)
{
    // Keys and values may follow the features that use them, so those wait.
    QByteArrayView name;
    std::vector<QByteArrayView> waiting, keys, values;
    quint64 extent = 4096;
    Reader reader{bytes};
    for (Field field; reader.next(field);) {
        switch (field.tag) {
        case block(1): name = field.bytes; break;
        case block(2): waiting.push_back(field.bytes); break;
        case block(3): keys.push_back(field.bytes); break;
        case block(4): values.push_back(field.bytes); break;
        case number(5): extent = field.value; break;
        }
    }
    if (reader.damaged)
        return false;
    static constexpr const char *kept[] = {"transportation", "water", "waterway", "water_name",
                                           "mountain_peak", "place", "park", "poi", "landcover"};
    if (std::none_of(std::begin(kept), std::end(kept), [&](const char *layer) { return name == layer; }))
        return true;
    if (extent == 0 || extent > 1 << 20)
        return false;

    // Decoded once, so that features sharing a value share its text.
    std::vector<QVariant> decoded(values.size());
    for (size_t i = 0; i < values.size(); ++i) {
        if (!readValue(values[i], decoded[i]))
            return false;
    }
    const QString layer = QString::fromLatin1(name);

    // What each key is for, found once: a tile can hold millions of tags. A name's role is its rank
    // in nameKeys, the best first.
    const qsizetype other = nameKeys.size(), kindKey = -1, heightKey = -2, rampKey = -3;
    std::vector<qsizetype> roles(keys.size(), other);
    for (size_t i = 0; i < keys.size(); ++i) {
        if (keys[i] == "class")
            roles[i] = kindKey;
        else if (keys[i] == "ele")
            roles[i] = heightKey;
        else if (keys[i] == "ramp")
            roles[i] = rampKey;
        else if (keys[i].startsWith("name"))
            roles[i] = std::find_if(nameKeys.begin(), nameKeys.end(),
                                    [&](const QByteArray &wanted) { return keys[i] == wanted; })
                - nameKeys.begin();
    }

    for (const auto &encoded : waiting) {
        MapFeature feature{MapFeature::Point, layer};
        quint64 type = 0;
        QByteArrayView tags, geometry;
        Reader message{encoded};
        for (Field field; message.next(field);) {
            // Only the packed form of tags and geometry is read, as the tile format declares them.
            switch (field.tag) {
            case block(2): tags = field.bytes; break;
            case number(3): type = field.value; break;
            case block(4): geometry = field.bytes; break;
            }
        }
        Reader pairs{tags};
        qsizetype best = other;
        while (!pairs.rest.isEmpty()) {
            const quint64 key = pairs.varint(), at = pairs.varint();
            if (pairs.damaged || key >= keys.size() || at >= decoded.size())
                return false;
            const qsizetype role = roles[key];
            const auto &value = decoded[at];
            const bool isText = value.typeId() == QMetaType::QString;
            if (role == kindKey && isText) {
                feature.kind = value.toString();
            } else if (role == heightKey && !isText && layer == u"mountain_peak") {
                // Higher than any mountain or deeper than any trench is wrong; NaN fails too.
                const double meters = value.toDouble();
                if (meters >= -11'000 && meters <= 9'000)
                    feature.height = qRound(meters);
            } else if (role == rampKey && !isText) {
                feature.ramp = value.toDouble() > 0;
            } else if (role >= 0 && role < best && isText && !value.toString().isEmpty()) {
                best = role;
                feature.name = value.toString();
            }
        }
        if (message.damaged || pairs.damaged)
            return false;
        // Of the land cover only the ice is drawn; a feature of unknown type has no shape.
        if (type < 1 || type > 3 || (layer == u"landcover" && feature.kind != u"ice"))
            continue;
        feature.shape = MapFeature::Shape(type - 1);
        if (!readGeometry(geometry, int(extent), pointsLeft, feature.parts))
            return false;
        if (!feature.parts.empty())
            features.push_back(std::move(feature));
    }
    return true;
}
} // namespace

std::vector<MapFeature> readTile(const QByteArray &data, const QStringList &languages)
{
    if (data.size() > maxBytes)
        return {};
    // "zh-Hans-CN" looks for name:zh-Hans-CN, name:zh-Hans and name:zh, then the next language.
    QList<QByteArray> nameKeys;
    for (QString language : languages) {
        while (!language.isEmpty()) {
            nameKeys += "name:" + language.toUtf8();
            language.truncate(qMax(language.lastIndexOf(u'-'), 0));
        }
    }
    nameKeys += {"name:en", "name_en", "name"};

    std::vector<MapFeature> features;
    qsizetype pointsLeft = maxPoints;
    Reader reader{data};
    for (Field field; reader.next(field);) {
        if (field.tag == block(3) && !readLayer(field.bytes, nameKeys, pointsLeft, features))
            return {};
    }
    if (reader.damaged)
        return {};
    return features;
}
