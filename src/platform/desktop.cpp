#include "desktop.h"

#include <QCursor>
#include <QGuiApplication>
#include <QScreen>

#ifdef Q_OS_MACOS
void setDesktopPresentation(bool enabled);
#endif

Desktop::Desktop(QWindow &window) : m_window(window)
{
    // The window manager can apply a final move or resize after screenChanged.
    m_refit.setSingleShot(true);
    m_refit.setInterval(50);
    connect(&m_refit, &QTimer::timeout, this, &Desktop::fillScreen);
    const auto refit = [this] {
        if (m_overlay && m_window.isVisible())
            m_refit.start();
    };
    connect(&window, &QWindow::xChanged, this, refit);
    connect(&window, &QWindow::yChanged, this, refit);
    connect(&window, &QWindow::widthChanged, this, refit);
    connect(&window, &QWindow::heightChanged, this, refit);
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

void Desktop::show()
{
    m_window.setFlag(Qt::FramelessWindowHint);
    m_window.setFlag(Qt::NoDropShadowWindowHint);
    if (auto *screen = QGuiApplication::screenAt(QCursor::pos()))
        m_window.setScreen(screen);
    m_overlay = true;
    followScreen(m_window.screen());
#ifdef Q_OS_WIN
    m_window.showFullScreen();
#else
    // Keep the translucent overlay on the user's current macOS Space.
    m_window.show();
#endif
    activate();
}

void Desktop::activate()
{
    // Open where the person is looking. Browsing inside the viewer never calls this.
    auto *screen = QGuiApplication::screenAt(QCursor::pos());
    if (m_overlay && screen && screen != m_window.screen())
        m_window.setGeometry(screen->geometry());
    if (m_window.windowState() == Qt::WindowMinimized)
        m_window.setWindowStates(m_window.windowStates() & ~Qt::WindowMinimized);
    if (QGuiApplication::platformName() != "offscreen") {
        m_window.raise();
        m_window.requestActivate();
    }
}

void Desktop::setDockHidden(bool hidden)
{
    // Every photo step reports here, and applying the options again would reset them first.
    if (m_dockHidden == hidden)
        return;
    m_dockHidden = hidden;
    updatePresentation();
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
    if (!m_overlay || !m_window.screen() || m_window.windowState() == Qt::WindowMinimized)
        return;
    const auto bounds = m_window.screen()->geometry();
    if (m_window.geometry() != bounds)
        m_window.setGeometry(bounds);
}

void Desktop::updatePresentation()
{
#ifdef Q_OS_MACOS
    if (QGuiApplication::platformName() == "cocoa") {
        const bool shown = m_overlay && m_window.isVisible();
        const bool active = QGuiApplication::applicationState() == Qt::ApplicationActive;
        // macOS applies these options only while the app is in front. Restoring them on losing
        // focus redraws this display's menu bar, which pulls ShotView back in front.
        if (!shown || active)
            setDesktopPresentation(shown && m_dockHidden);
        if (shown && active)
            fillScreen();
    }
#endif
}
