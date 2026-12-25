#include "viewport.h"

#include <algorithm>
#include <cmath>

Viewport::Viewport(QObject *parent) : QObject(parent)
{
    m_idle.setInterval(2000);
    m_idle.setSingleShot(true);
    connect(&m_idle, &QTimer::timeout, this, [this] { show(Hidden); });
    wake();
}

int Viewport::headerHeight() const
{
    if (m_nativeMenuInset >= 0)
        return m_nativeMenuInset;
    if (m_surface.height() <= 530)
        return 48;
    if (m_surface.width() <= 740)
        return 96;
    return std::clamp(qRound(m_surface.height() * .09), 64, 88);
}

int Viewport::dockHeight() const
{
    if (m_surface.height() <= 530)
        return 46;
    if (!m_filmstrip)
        return 46;
    return m_surface.width() <= 740 ? 116 : 78;
}

int Viewport::bottomInset() const
{
    return dockHeight() + (m_surface.height() <= 530 ? 7 : 10);
}

// Where the center of a fitted photo stands. Beside the room aside, every photo shares one center line,
// so that nothing slides while browsing between tall and wide ones.
QPointF Viewport::home() const
{
    QPointF home(m_surface.width() / 2., m_surface.height() / 2.);
    if (m_immersive)
        return home;
    if (m_aside.width() > 0)
        home.rx() = (sideMargin() + m_surface.width() - m_aside.width()) / 2.;
    if (m_aside.height() > 0) {
        const double half = rotatedSize().height() * fitScale() / 2;
        home.ry() = std::min(home.y(), m_surface.height() - bottomInset() - m_aside.height() - half);
    }
    return home;
}

QSize Viewport::rotatedSize() const
{
    return m_rotation % 180 == 0 ? m_source : m_source.transposed();
}

double Viewport::fitScale() const
{
    if (m_surface.isEmpty() || m_source.isEmpty())
        return 1;
    const double width = m_surface.width();
    const double height = m_surface.height();
    const double margin = m_aside.width() > 0 ? sideMargin() + m_aside.width()
        : m_aside.height() > 0 || width < 740 ? 16 : std::min(260., width * .2);
    // Keep the photo centered on screen while clearing both control areas.
    const double reserved = m_aside.height() > 0 ? headerHeight() + bottomInset() + m_aside.height()
        : 2 * std::max(headerHeight(), bottomInset());
    const auto size = rotatedSize();
    return std::min({1., std::max(1., width - (m_immersive ? 0 : margin)) / size.width(),
                     std::max(1., height - (m_immersive ? 0 : reserved)) / size.height()});
}

void Viewport::layout()
{
    if (m_fitting)
        m_scale = fitScale();
    const auto size = rotatedSize();
    const double width = size.width() * m_scale;
    const double height = size.height() * m_scale;
    if (!m_fitting || m_repositioned) {
        // Preserve the zoom anchor even when the photo fits. Keep a portion reachable.
        const double dx = std::max(0., (m_surface.width() + width) / 2 - std::min(48., width));
        const double dy = (m_surface.height() + height) / 2 - std::min(48., height);
        m_pan.setX(std::clamp(m_pan.x(), -dx, dx));
        m_pan.setY(std::clamp(m_pan.y(), std::min(0., headerHeight() - dy),
                              std::max(0., dy - dockHeight())));
    }
    emit geometryChanged();
}

void Viewport::setSurface(QSize size)
{
    if (m_surface == size)
        return;
    m_surface = size;
    emit surfaceChanged();
    layout();
}

void Viewport::setSource(QSize size)
{
    if (m_source == size)
        return;
    m_source = size;
    m_fitting = true;
    m_repositioned = false;
    m_pan = {};
    layout();
    // Automatic slide changes are not user activity.
    if (!m_immersive)
        wake();
}

void Viewport::setRotation(int degrees)
{
    if (m_rotation == degrees)
        return;
    m_rotation = degrees;
    m_repositioned = false;
    m_pan = {};
    layout();
}

void Viewport::setImmersive(bool value)
{
    if (m_immersive == value)
        return;
    m_immersive = value;
    fit();
}

void Viewport::setFilmstrip(bool value)
{
    if (m_filmstrip == value)
        return;
    m_filmstrip = value;
    layout();
}

void Viewport::setNativeMenuInset(int inset)
{
    if (m_nativeMenuInset == inset)
        return;
    m_nativeMenuInset = inset;
    layout();
}

void Viewport::setAside(QSize size)
{
    if (m_aside == size)
        return;
    const auto old = home();
    m_aside = size;
    // A zoomed or moved photo stays where it is.
    if (!m_fitting || m_repositioned)
        m_pan += old - home();
    layout();
}

void Viewport::fit()
{
    m_fitting = true;
    m_repositioned = false;
    m_pan = {};
    layout();
    wake();
}

void Viewport::actualSize()
{
    zoomBy(1 / m_scale, center());
}

void Viewport::zoomBy(double factor, QPointF anchor)
{
    if (m_source.isEmpty() || !std::isfinite(factor) || factor <= 0)
        return;
    const double fitted = fitScale();
    const double next = std::clamp(m_scale * factor, std::min(.1, fitted), 5.);
    if (m_scale > fitted && (next <= fitted || qFuzzyCompare(next, fitted))) {
        fit();
        return;
    }
    m_fitting = false;
    m_pan += (anchor - center()) * (1 - next / m_scale);
    m_scale = next;
    layout();
    show(m_scale > fitted ? Hidden : All);
}

void Viewport::panBy(QPointF delta)
{
    if (m_source.isEmpty() || m_surface.isEmpty() || delta.isNull())
        return;
    m_repositioned = true;
    m_pan += delta;
    layout();
    show(m_scale > fitScale() ? Hidden : All);
}

void Viewport::setIdleDelay(int milliseconds)
{
    const int delay = qMax(500, milliseconds);
    if (delay == idleDelay())
        return;
    m_idle.setInterval(delay);
    emit idleDelayChanged();
}

void Viewport::show(Controls controls)
{
    if (m_pinned || controls == Hidden)
        m_idle.stop();
    else
        m_idle.start();
    if (m_controls == controls)
        return;
    m_controls = controls;
    emit controlsChanged();
}

void Viewport::wake()
{
    show(All);
}

void Viewport::setPinned(bool value)
{
    if (m_pinned == value)
        return;
    m_pinned = value;
    emit pinnedChanged();
    show(m_scale <= fitScale() ? All : m_controls);
}

void Viewport::pointerMoved(QPointF point)
{
    // Keep the dock open across small pointer reversals at its reveal boundary.
    const int bottomMargin = m_controls == Bottom ? 34 : 18;
    if (m_scale <= fitScale())
        wake();
    else if (m_nativeMenuInset < 0 && point.y() <= headerHeight())
        show(Top);
    else if (point.y() >= m_surface.height() - dockHeight() - bottomMargin)
        show(Bottom);
    else
        show(Hidden);
}
