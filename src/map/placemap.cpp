#include "map/placemap.h"

#include "map/mapnames.h"
#include "map/mappicture.h"
#include "map/regions.h"

#include <QFontMetricsF>
#include <QMutex>
#include <QPainter>
#include <QPolygonF>
#include <QQuickImageProvider>
#include <QStandardPaths>

#include <algorithm>
#include <cmath>
#include <functional>
#include <numbers>
#include <utility>
#include <vector>

using namespace std::chrono_literals;
using namespace Qt::StringLiterals;

namespace {
constexpr auto calm = 250ms; // after the last change, before anything is fetched
constexpr double nearest = 11 / 1.6; // meters a point, at the closest scale

QFont fontOf(MapName::Kind kind)
{
#ifdef Q_OS_MACOS
    QFont font(u"Avenir Next"_s);
#else
    QFont font(u"Segoe UI"_s);
#endif
    const bool place = kind == MapName::Place;
    font.setPixelSize(place ? 20 : 12);
    font.setWeight(place ? QFont::DemiBold : QFont::Medium);
    font.setLetterSpacing(QFont::AbsoluteSpacing, place ? -.2 : 0);
    font.setItalic(kind == MapName::Water);
    return font;
}

constexpr double lineOf(MapName::Kind kind)
{
    return kind == MapName::Place ? 26 : 16;
}

QSizeF sizeOf(const QString &text, MapName::Kind kind)
{
    const QFontMetricsF metrics(fontOf(kind));
    const auto lines = text.split(u'\n');
    double width = 0;
    for (const auto &line : lines)
        width = std::max(width, metrics.horizontalAdvance(line));
    return {width, lines.size() * lineOf(kind)};
}

QString wholeText(const MapName &name)
{
    return name.height.isEmpty() ? name.text : name.text + u' ' + name.height;
}

QRectF boxOf(const MapName &name)
{
    const auto size = sizeOf(wholeText(name), name.kind);
    switch (name.kind) {
    case MapName::Place:
        return {name.at + QPointF(name.left ? -14 - size.width() : 14, 2), size};
    case MapName::Water:
        return {name.at - QPointF(size.width(), size.height()) / 2, size};
    default:
        return {name.at + QPointF(name.left ? -9 - size.width() : 9, -size.height() / 2), size};
    }
}

void write(QPainter &painter, const MapName &name)
{
    const auto font = fontOf(name.kind);
    const QFontMetricsF metrics(font);
    const auto box = boxOf(name);
    double base = box.top() + (lineOf(name.kind) - metrics.ascent() - metrics.descent()) / 2 + metrics.ascent();
    painter.setFont(font);
    painter.setPen(Qt::white);
    const auto lines = name.text.split(u'\n');
    for (const auto &line : lines) {
        const bool right = name.kind == MapName::Place && name.left;
        painter.drawText(QPointF(right ? box.right() - metrics.horizontalAdvance(line) : box.left(), qRound(base)), line);
        base += lineOf(name.kind);
    }
    // On its own, or it would stand turned around behind a name that reads from the right.
    painter.setPen(QColor(255, 255, 255, 199));
    painter.drawText(QPointF(box.right() - metrics.horizontalAdvance(name.height), qRound(base - lineOf(name.kind))),
                     name.height);
}

void mark(QPainter &painter, const MapName &name)
{
    painter.setPen(Qt::NoPen);
    painter.setBrush(Qt::white);
    if (name.kind == MapName::Town)
        painter.drawEllipse(name.at, 2.2, 2.2);
    else if (name.kind == MapName::Peak)
        painter.drawPolygon(QPolygonF{name.at + QPointF(0, -3), name.at + QPointF(3.5, 3), name.at + QPointF(-3.5, 3)});
}

// Blurs rows and turns them into columns, so that a second time blurs the columns and turns them back.
std::vector<float> blurred(const std::vector<float> &ink, int width, double sigma)
{
    const int height = int(ink.size()) / width, reach = int(std::ceil(3 * sigma));
    std::vector<float> weights;
    for (int i = -reach; i <= reach; ++i)
        weights.push_back(float(std::exp(-i * i / (2 * sigma * sigma)) / (sigma * std::sqrt(2 * std::numbers::pi))));
    std::vector<float> turned(ink.size());
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            float sum = 0;
            for (int i = std::max(-reach, -x); i <= std::min(reach, width - 1 - x); ++i)
                sum += ink[size_t(y) * width + x + i] * weights[i + reach];
            turned[size_t(x) * height + y] = sum;
        }
    }
    return turned;
}

// The shadow that keeps a name readable on the lines it crosses.
void shade(QImage &picture, const MapName &name)
{
    const double ratio = picture.devicePixelRatio();
    const auto box = boxOf(name).adjusted(-12, -12, 12, 12);
    const QRect area = QRectF(box.topLeft() * ratio, box.size() * ratio).toAlignedRect() & picture.rect();
    if (area.isEmpty())
        return;
    QImage letters(area.size(), QImage::Format_ARGB32_Premultiplied);
    letters.setDevicePixelRatio(ratio);
    letters.fill(Qt::transparent);
    QPainter painter(&letters);
    painter.translate(-QPointF(area.topLeft()) / ratio);
    write(painter, name);
    painter.end();
    std::vector<float> ink;
    ink.reserve(size_t(area.width()) * area.height());
    for (int y = 0; y < area.height(); ++y) {
        const auto *line = reinterpret_cast<const QRgb *>(letters.constScanLine(y));
        for (int x = 0; x < area.width(); ++x)
            ink.push_back(qAlpha(line[x]) / 255.f);
    }
    // 3 and 7 points wide in CSS, whose blur is half that.
    const auto close = blurred(blurred(ink, area.width(), 1.5 * ratio), area.height(), 1.5 * ratio);
    const auto wide = blurred(blurred(ink, area.width(), 3.5 * ratio), area.height(), 3.5 * ratio);
    for (int y = 0; y < area.height(); ++y) {
        auto *line = reinterpret_cast<QRgb *>(picture.scanLine(area.y() + y)) + area.x();
        for (int x = 0; x < area.width(); ++x) {
            const size_t at = size_t(y) * area.width() + x;
            const float left = (1 - .8f * close[at]) * (1 - .5f * wide[at]), dark = 1 - left;
            // Crossing streets are as bright as the letters, so the lines also fade around a name.
            const float soft = left * (1 - .85f * std::min(1.f, 3 * wide[at]));
            const auto mixed = [&](int old, int shadow) { return qRound(old * soft + shadow * dark); };
            line[x] = qRgba(mixed(qRed(line[x]), 9), mixed(qGreen(line[x]), 10), mixed(qBlue(line[x]), 13),
                            mixed(qAlpha(line[x]), 255));
        }
    }
}

// The part of the land a view shows, in meters from its place.
QRectF reachOf(const MapView &view)
{
    return {-view.dot * view.metersPerPoint, view.size * view.metersPerPoint};
}

double metersBetween(QPointF a, QPointF b)
{
    const double east = std::remainder(a.x() - b.x(), 360) * std::cos(qDegreesToRadians(a.y()));
    return std::hypot(east, a.y() - b.y()) * 111'320;
}
} // namespace

// The finished picture, on its way to the screen.
struct PlaceMap::Frame {
    QMutex mutex;
    QImage image;
};

// Lives on the thread of its PlaceMap, which outlives it.
class MapDrawer : public QObject
{
public:
    template<typename... Servers>
    explicit MapDrawer(PlaceMap *owner, const Servers &...servers)
        : owner(owner), tiles(servers..., this)
    {
        connect(&tiles, &MapTiles::ready, this, [this](const MapData &found) {
            data = found;
            draw();
        });
        connect(&tiles, &MapTiles::failed, this, [this] {
            tell([owner = this->owner] { owner->fail(); });
        });
    }

    void start(quint64 number, const PlaceMap::Wanted &view)
    {
        if (number != owner->m_latest)
            return;
        current = number;
        wanted = view;
        auto needed = wanted.view;
        needed.metersPerPoint = metersPerPoint(data, wanted.closer);
        // A hair larger, for the last digits of the numbers.
        if (data.view.place == needed.place && reachOf(data.view).adjusted(-1, -1, 1, 1).contains(reachOf(needed)))
            draw();
        else
            tiles.fetch(wanted.view);
    }

    void stop() { tiles.cancel(); }

    // A large city takes some 20 MB, and comes back from its files within 0.1 s.
    void letGo() { data = {}; }

private:
    void draw()
    {
        if (current != owner->m_latest)
            return;
        auto view = wanted.view;
        view.metersPerPoint = metersPerPoint(data, wanted.closer);
        const auto names = chooseNames(data, view, regionAt(view.place).sea, sizeOf);
        if (current != owner->m_latest)
            return;
        auto picture = drawMap(data, view, wanted.pixelRatio);
        for (const auto &name : names)
            shade(picture, name);
        if (!picture.isNull()) {
            QPainter painter(&picture);
            painter.setRenderHint(QPainter::Antialiasing);
            for (const auto &name : names) {
                mark(painter, name);
                if (name.kind != MapName::Place)
                    write(painter, name);
            }
        }
        const auto &place = names.front();
        tell([owner = owner, drawn = PlaceMap::Drawn{wanted, picture, {-view.dot, view.size}, place.text, place.left,
                                                     view.metersPerPoint}] { owner->take(drawn); });
    }

    // On the owner's thread, unless something newer is wanted by then.
    void tell(const std::function<void()> &result)
    {
        QMetaObject::invokeMethod(owner, [owner = owner, number = current, result] {
            if (number == owner->m_latest)
                result();
        });
    }

    PlaceMap *owner;
    MapTiles tiles;
    quint64 current = 0;
    PlaceMap::Wanted wanted;
    MapData data;
};

PlaceMap::PlaceMap(QObject *parent)
    : QObject(parent), m_frame(std::make_shared<Frame>()), m_drawer(std::make_unique<MapDrawer>(this))
{
    begin();
}

PlaceMap::PlaceMap(const QUrl &map, const QUrl &land, const QString &folder, std::chrono::milliseconds limit,
                   QObject *parent)
    : QObject(parent), m_frame(std::make_shared<Frame>()),
      m_drawer(std::make_unique<MapDrawer>(this, map, land, folder, limit))
{
    begin();
}

void PlaceMap::begin()
{
    m_rest.setSingleShot(true);
    m_rest.setInterval(calm);
    connect(&m_rest, &QTimer::timeout, this, &PlaceMap::start);
    m_drawer->moveToThread(&m_thread);
    m_thread.start();
}

PlaceMap::~PlaceMap()
{
    ++m_latest;
    m_thread.quit();
    m_thread.wait();
}

QQuickImageProvider *PlaceMap::imageProvider() const
{
    class Provider final : public QQuickImageProvider
    {
    public:
        explicit Provider(std::shared_ptr<Frame> frame) : QQuickImageProvider(Image), frame(std::move(frame)) {}
        QImage requestImage(const QString &, QSize *size, const QSize &) override
        {
            const QMutexLocker lock(&frame->mutex);
            *size = frame->image.size();
            return frame->image;
        }

    private:
        std::shared_ptr<Frame> frame;
    };
    return new Provider(m_frame);
}

void PlaceMap::show(QPointF place, QSizeF size, QPointF point, bool closer, double pixelRatio)
{
    const auto sameView = [&](const Wanted &other) {
        return other.view.size == size && other.view.dot == point && other.pixelRatio == pixelRatio;
    };
    if (m_state == u"hidden" || !isFor(place, closer)) {
        cancel();
        m_metersPerPoint = nearest;
        m_wanted.view.place = place;
        m_wanted.closer = closer;
        setState(u"waiting"_s);
    } else if (m_state == u"ready" && sameView(m_drawn.wanted)) {
        m_wanted = m_drawn.wanted;
        cancel();
        return;
    } else if (m_state == u"waiting" && !m_rest.isActive() && sameView(m_wanted)) {
        return; // on its way
    }
    m_wanted.view.size = size;
    m_wanted.view.dot = point;
    m_wanted.view.metersPerPoint = metersPerPoint({}, closer);
    m_wanted.pixelRatio = pixelRatio;
    m_rest.start();
}

bool PlaceMap::isFor(QPointF place, bool closer) const
{
    return closer == m_wanted.closer && metersBetween(place, m_wanted.view.place) <= m_metersPerPoint;
}

void PlaceMap::hide()
{
    cancel();
    QMetaObject::invokeMethod(m_drawer.get(), [drawer = m_drawer.get()] { drawer->letGo(); });
    // A finished map stays for the next look at this photo.
    if (m_state != u"ready")
        setState(u"hidden"_s);
}

void PlaceMap::rest()
{
    if (m_rest.isActive())
        m_rest.start();
}

void PlaceMap::retry()
{
    if (m_state == u"failed" || m_behind)
        start();
}

void PlaceMap::networkChanged(QNetworkInformation::Reachability now)
{
    const bool wasOffline = std::exchange(m_offline, now != QNetworkInformation::Reachability::Online
                                                         && now != QNetworkInformation::Reachability::Unknown);
    if (wasOffline && now == QNetworkInformation::Reachability::Online)
        retry();
}

void PlaceMap::start()
{
    m_rest.stop();
    m_behind = false;
    QMetaObject::invokeMethod(m_drawer.get(), [drawer = m_drawer.get(), number = ++m_latest, wanted = m_wanted] {
        drawer->start(number, wanted);
    });
}

void PlaceMap::cancel()
{
    m_rest.stop();
    m_behind = false;
    ++m_latest;
    QMetaObject::invokeMethod(m_drawer.get(), [drawer = m_drawer.get()] { drawer->stop(); });
}

void PlaceMap::take(const Drawn &drawn)
{
    {
        const QMutexLocker lock(&m_frame->mutex);
        m_frame->image = drawn.picture;
    }
    m_drawn = drawn;
    m_drawn.picture = {};
    m_metersPerPoint = drawn.metersPerPoint;
    m_picture = u"image://map/%1"_s.arg(++m_sequence);
    m_state = u"ready"_s;
    emit changed();
}

void PlaceMap::fail()
{
    // A map that only had to grow with the window stays as it is.
    m_behind = m_state == u"ready";
    if (!m_behind)
        setState(u"failed"_s);
    if (m_watching)
        return;
    m_watching = true;
    if (!QNetworkInformation::loadBackendByFeatures(QNetworkInformation::Feature::Reachability))
        return;
    auto *network = QNetworkInformation::instance();
    networkChanged(network->reachability());
    connect(network, &QNetworkInformation::reachabilityChanged, this, &PlaceMap::networkChanged);
}

void PlaceMap::setState(const QString &state)
{
    if (m_state == state)
        return;
    m_state = state;
    emit changed();
}
