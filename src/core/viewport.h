#pragma once

#include <QObject>
#include <QPointF>
#include <QSize>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

class Viewport : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QSize surface READ surface WRITE setSurface NOTIFY geometryChanged)
    Q_PROPERTY(QSize source READ source WRITE setSource NOTIFY geometryChanged)
    Q_PROPERTY(int rotation READ rotation WRITE setRotation NOTIFY geometryChanged)
    Q_PROPERTY(bool immersive READ immersive WRITE setImmersive NOTIFY geometryChanged)
    Q_PROPERTY(bool filmstrip READ filmstrip WRITE setFilmstrip NOTIFY geometryChanged)
    Q_PROPERTY(int nativeMenuInset READ nativeMenuInset WRITE setNativeMenuInset NOTIFY geometryChanged)
    // Room kept free of the fitted photo, at the right of it and below it.
    Q_PROPERTY(int sideMargin READ sideMargin NOTIFY surfaceChanged)
    Q_PROPERTY(QSize aside READ aside WRITE setAside NOTIFY geometryChanged)
    Q_PROPERTY(bool pinned READ pinned WRITE setPinned NOTIFY pinnedChanged)
    Q_PROPERTY(int headerHeight READ headerHeight NOTIFY geometryChanged)
    Q_PROPERTY(int dockHeight READ dockHeight NOTIFY geometryChanged)
    Q_PROPERTY(bool repositioned READ repositioned NOTIFY geometryChanged)
    Q_PROPERTY(double scale READ scale NOTIFY geometryChanged)
    Q_PROPERTY(double fitScale READ fitScale NOTIFY geometryChanged)
    Q_PROPERTY(QPointF center READ center NOTIFY geometryChanged)
    Q_PROPERTY(Controls controls READ controls NOTIFY controlsChanged)
    Q_PROPERTY(int idleDelay READ idleDelay WRITE setIdleDelay NOTIFY idleDelayChanged)

public:
    enum Controls { Hidden, All, Top, Bottom };
    Q_ENUM(Controls)

    explicit Viewport(QObject *parent = nullptr);

    QSize surface() const { return m_surface; }
    QSize source() const { return m_source; }
    int rotation() const { return m_rotation; }
    bool immersive() const { return m_immersive; }
    bool filmstrip() const { return m_filmstrip; }
    int nativeMenuInset() const { return m_nativeMenuInset; }
    int sideMargin() const { return qMin(48, qRound(m_surface.width() * .03)); }
    QSize aside() const { return m_aside; }
    bool pinned() const { return m_pinned; }
    int headerHeight() const;
    int dockHeight() const;
    bool repositioned() const { return m_repositioned; }
    double scale() const { return m_scale; }
    double fitScale() const;
    QPointF center() const { return home() + m_pan; }
    Controls controls() const { return m_controls; }

    void setSurface(QSize size);
    void setSource(QSize size);
    void setRotation(int degrees);
    void setImmersive(bool value);
    void setFilmstrip(bool value);
    void setNativeMenuInset(int inset);
    void setAside(QSize size);
    void setPinned(bool value);
    int idleDelay() const { return m_idle.interval(); }
    void setIdleDelay(int milliseconds);

    Q_INVOKABLE void fit();
    Q_INVOKABLE void actualSize();
    Q_INVOKABLE void zoomBy(double factor, QPointF anchor);
    Q_INVOKABLE void panBy(QPointF delta);
    Q_INVOKABLE void pointerMoved(QPointF point);
    Q_INVOKABLE void wake();

signals:
    void surfaceChanged();
    void geometryChanged();
    void controlsChanged();
    void pinnedChanged();
    void idleDelayChanged();

private:
    int bottomInset() const;
    QPointF home() const;
    QSize rotatedSize() const;
    void layout();
    void show(Controls controls);

    QSize m_surface;
    QSize m_source;
    int m_rotation = 0;
    bool m_immersive = false;
    bool m_filmstrip = true;
    int m_nativeMenuInset = -1; // A negative inset selects the in-window header.
    QSize m_aside;
    bool m_pinned = false;
    bool m_fitting = true;
    bool m_repositioned = false;
    double m_scale = 1;
    QPointF m_pan;
    Controls m_controls = All;
    QTimer m_idle;
};
