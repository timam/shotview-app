#include "desktop.h"

#include <QCursor>
#include <QGuiApplication>
#include <QScreen>

#ifdef Q_OS_MACOS
void setDesktopPresentation(bool enabled);
#endif

Desktop::Desktop(QWindow &window) : m_window(window)
{
    connect(&window, &QWindow::screenChanged, this, &Desktop::followScreen);
    connect(&window, &QWindow::visibleChanged, this, &Desktop::updatePresentation);
    connect(qGuiApp, &QGuiApplication::applicationStateChanged, this, &Desktop::updatePresentation);
    connect(qGuiApp, &QGuiApplication::aboutToQuit, this, [this] {
        m_overlay = false;
        updatePresentation();
    });
}

Desktop::~Desktop()
{
    m_overlay = false;
    updatePresentation();
}

void Desktop::show(bool windowed)
{
    if (auto *screen = QGuiApplication::screenAt(QCursor::pos()))
        m_window.setScreen(screen);
    followScreen(m_window.screen());
    const auto available = m_window.screen()->availableGeometry();
    QRect initial(QPoint(), QSize(1280, 800).boundedTo(available.size() * 0.9));
    initial.moveCenter(available.center());
    m_window.setGeometry(initial);
    if (windowed)
        m_window.showNormal();
    else
        toggle();
    activate();
}

void Desktop::toggle()
{
    m_overlay = !m_overlay;
    if (m_overlay)
        m_normalGeometry = m_window.geometry();
    updatePresentation();
    m_window.setFlag(Qt::FramelessWindowHint, m_overlay);
    m_window.setFlag(Qt::NoDropShadowWindowHint, m_overlay);
    if (m_overlay) {
        fillScreen();
#ifdef Q_OS_WIN
        m_window.showFullScreen();
#else
        // Native fullscreen creates another Space on macOS.
        m_window.showNormal();
#endif
    } else {
        m_window.showNormal();
        const auto available = m_window.screen()->availableGeometry();
        if (!available.intersects(m_normalGeometry)) {
            m_normalGeometry.setSize(m_normalGeometry.size().boundedTo(available.size()));
            m_normalGeometry.moveCenter(available.center());
        }
        m_window.setGeometry(m_normalGeometry);
    }
}

void Desktop::activate()
{
    if (m_window.windowState() == Qt::WindowMinimized)
        m_window.setWindowStates(m_window.windowStates() & ~Qt::WindowMinimized);
    if (QGuiApplication::platformName() != "offscreen") {
        m_window.raise();
        m_window.requestActivate();
    }
}

void Desktop::followScreen(QScreen *screen)
{
    disconnect(m_geometryChanged);
    if (screen) {
        m_geometryChanged = connect(screen, &QScreen::geometryChanged, this, &Desktop::fillScreen);
        fillScreen();
    }
}

void Desktop::fillScreen()
{
    if (m_overlay && m_window.screen())
        m_window.setGeometry(m_window.screen()->geometry());
}

void Desktop::updatePresentation()
{
#ifdef Q_OS_MACOS
    if (QGuiApplication::platformName() == "cocoa") {
        const bool active = m_overlay && m_window.isVisible()
            && QGuiApplication::applicationState() == Qt::ApplicationActive;
        setDesktopPresentation(active);
        if (active)
            fillScreen();
    }
#endif
}
