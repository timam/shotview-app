#pragma once

#include "map/maptiles.h"

#include <QImage>
#include <QNetworkInformation>
#include <QObject>
#include <QPointF>
#include <QRectF>
#include <QSizeF>
#include <QString>
#include <QThread>
#include <QTimer>
#include <QUrl>

#include <atomic>
#include <chrono>
#include <memory>

class MapDrawer;
class QQuickImageProvider;

// The map around the open photo's place, as one picture with its names. Fetching, choosing names and
// drawing stay on other threads, and a late result never replaces a newer photo's map.
class PlaceMap : public QObject
{
    Q_OBJECT
    // hidden, waiting, ready or failed. A failed map stays failed while it is tried again.
    Q_PROPERTY(QString state READ state NOTIFY changed)
    // The last map stays here with its name until the next one is drawn, so that it can fade.
    Q_PROPERTY(QString picture READ picture NOTIFY changed)
    // Where the picture lies around the photo's point.
    Q_PROPERTY(QRectF frame READ frame NOTIFY changed)
    // The photo's place, in one or two lines, or empty. Only its shadow is in the picture, so that it can
    // be selected. From the internet: show it as plain text.
    Q_PROPERTY(QString name READ name NOTIFY changed)
    // The name ends left of the point instead of starting right of it.
    Q_PROPERTY(bool nameLeft READ nameLeft NOTIFY changed)

public:
    explicit PlaceMap(QObject *parent = nullptr);
    // Other servers and limits, for tests.
    PlaceMap(const QUrl &map, const QUrl &land, const QString &folder, std::chrono::milliseconds limit,
             QObject *parent = nullptr);
    ~PlaceMap() override;

    QString state() const { return m_state; }
    QString picture() const { return m_picture; }
    QRectF frame() const { return m_drawn.frame; }
    QString name() const { return m_drawn.name; }
    bool nameLeft() const { return m_drawn.nameLeft; }
    QQuickImageProvider *imageProvider() const;

    // Longitude and latitude, the picture's size and the photo's point in it. closer where the map has the
    // whole panel. Fetches only once nothing has changed for a moment, and only what isn't here yet.
    Q_INVOKABLE void show(QPointF place, QSizeF size, QPointF point, bool closer, double pixelRatio);
    // Ends every request.
    Q_INVOKABLE void hide();
    // Another photo came. Its place follows, so wait for it.
    Q_INVOKABLE void rest();
    Q_INVOKABLE void retry();
    // Whether the state is about a photo's place: a map may still be another photo's until show().
    Q_INVOKABLE bool isFor(QPointF place, bool closer) const;
    // Tries a failed map again when the network is back.
    void networkChanged(QNetworkInformation::Reachability now);

signals:
    void changed();

private:
    friend MapDrawer;
    struct Wanted {
        MapView view{}; // at the widest scale the place can have
        bool closer = false;
        double pixelRatio = 1;
    };
    struct Drawn {
        Wanted wanted;
        QImage picture; // null once it is in the frame
        QRectF frame;
        QString name;
        bool nameLeft = false;
        double metersPerPoint = 0;
    };
    struct Frame;

    void begin();
    void start();
    void cancel();
    void take(const Drawn &drawn);
    void fail();
    void setState(const QString &state);

    QString m_state = QStringLiteral("hidden"), m_picture;
    Wanted m_wanted;
    Drawn m_drawn;
    std::shared_ptr<Frame> m_frame;
    double m_metersPerPoint = 0; // of the map on screen, or the closest there is
    quint64 m_sequence = 0;
    QTimer m_rest;
    bool m_watching = false, m_offline = false;
    bool m_behind = false; // the map on screen failed to grow
    std::atomic<quint64> m_latest = 0; // the work whose result still counts
    QThread m_thread;
    std::unique_ptr<MapDrawer> m_drawer;
};
