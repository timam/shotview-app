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
    // The Dock and menu bar hide only while a photo is open.
    void setPhotoOpen(bool open);

private:
    void followScreen(QScreen *screen);
    void fillScreen();
    void updatePresentation();

    QWindow &m_window;
    QMetaObject::Connection m_geometryChanged;
    QTimer m_refit;
    bool m_overlay = false;
    bool m_photoOpen = false;
};
