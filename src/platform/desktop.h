#pragma once

#include <QObject>
#include <QRect>
#include <QWindow>

class Desktop : public QObject
{
public:
    explicit Desktop(QWindow &window);
    ~Desktop() override;

    void show(bool windowed);
    void toggle();
    void activate();

private:
    void followScreen(QScreen *screen);
    void fillScreen();
    void updatePresentation();

    QWindow &m_window;
    QMetaObject::Connection m_geometryChanged;
    QRect m_normalGeometry;
    bool m_overlay = false;
};
