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
    void activate();

private:
    void followScreen(QScreen *screen);
    void fillScreen();
    void updatePresentation();

    QWindow &m_window;
    QMetaObject::Connection m_geometryChanged;
    QTimer m_refit;
    bool m_overlay = false;
};
