#pragma once

#include <QObject>
#include <QTimer>
#include <QWindow>

class Desktop : public QObject
{
public:
    explicit Desktop(QWindow &window);
    ~Desktop() override;

    void show();
    // Raise the viewer and move it to the display under the pointer.
    void activate();
    // The Dock and menu bar hide for an open photo or the tour.
    void setDockHidden(bool hidden);

private:
    void followScreen(QScreen *screen);
    void fillScreen();
    void updatePresentation();

    QWindow &m_window;
    QMetaObject::Connection m_geometryChanged;
    QTimer m_refit;
    bool m_overlay = false;
    bool m_dockHidden = false;
};
