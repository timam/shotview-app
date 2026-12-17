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
    if (m_surface.width() <= 900)
        return m_filmstrip ? 113 : 56;
    return std::clamp(qRound(m_surface.height() * .1), 78, 98);
}

int Viewport::bottomInset() const
{
    const auto height = m_surface.height();
    const int gap = height <= 530 ? 7 : std::clamp(qRound(height * .0165), 10, 20);
    return dockHeight() + gap;
}

double Viewport::arrowInset() const
{
    return m_surface.width() * (m_surface.width() <= 990 ? .02 : .0355);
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
    const double margin = width < 740 ? 16 : std::min(260., width * .2);
    const double reserved = headerHeight() + bottomInset();
    const auto size = rotatedSize();
    return std::min({1., std::max(1., width - (m_immersive ? 0 : margin)) / size.width(),
                     std::max(1., height - (m_immersive ? 0 : reserved)) / size.height()});
}

void Viewport::layout()
{
    const auto fit = fitScale();
    if (m_fitting)
        m_scale = fit;
    const auto size = rotatedSize();
    const double dx = std::max(0., (size.width() * m_scale - m_surface.width()) / 2);
    const double dy = (size.height() * m_scale - m_surface.height()) / 2;
    m_pan.setX(std::clamp(m_pan.x(), -dx, dx));
    // Fit between the controls until the image reaches the window edges.
    if (dy < 0) {
        const double offset = m_immersive ? 0 : (headerHeight() - bottomInset()) / 2.;
        m_pan.setY(std::clamp(offset, dy, -dy));
    } else {
        m_pan.setY(std::clamp(m_pan.y(), -dy, dy));
    }
    emit geometryChanged();
}

void Viewport::setSurface(QSize size)
{
    if (m_surface == size)
        return;
    m_surface = size;
    layout();
}

void Viewport::setSource(QSize size)
{
    if (m_source == size)
        return;
    m_source = size;
    m_fitting = true;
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

void Viewport::fit()
{
    m_fitting = true;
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
    if (m_scale > fitted && next <= fitted) {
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
    if (m_scale <= fitScale())
        return;
    m_pan += delta;
    layout();
    show(Hidden);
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
    const double side = arrowInset() + (m_surface.width() <= 740 ? 38 : 48) + 8;
    if (m_scale <= fitScale())
        wake();
    else if (point.y() <= headerHeight())
        show(Top);
    else if (point.y() >= m_surface.height() - dockHeight() - 18)
        show(Bottom);
    else if (point.x() <= side)
        show(Left);
    else if (point.x() >= m_surface.width() - side)
        show(Right);
    else
        show(Hidden);
}
