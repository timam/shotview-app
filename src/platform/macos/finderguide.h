#pragma once

#include <QList>
#include <QMargins>
#include <QObject>
#include <QRect>
#include <QTimer>

// Leads a person without a photo to Finder, and finds room for words beside its windows.
class FinderGuide : public QObject
{
    Q_OBJECT
    // The start screen is showing. Nothing is watched otherwise.
    Q_PROPERTY(bool watching READ watching WRITE setWatching NOTIFY changed)
    // The viewer's window, in desktop coordinates.
    Q_PROPERTY(QRect viewer READ viewer WRITE setViewer NOTIFY changed)
    // Finder is in front of the start screen.
    Q_PROPERTY(bool guiding READ guiding NOTIFY changed)
    // The largest free place beside Finder's windows, inside the viewer. Empty when there is none.
    Q_PROPERTY(QRect area READ area NOTIFY changed)

public:
    // Tests turn observing off, so the real Finder can't disturb them.
    explicit FinderGuide(QObject *parent = nullptr, bool observe = true);
    ~FinderGuide() override;
    static QRect freeArea(const QRect &viewer, const QMargins &reserved, const QList<QRect> &windows);

    bool watching() const { return m_watching; }
    void setWatching(bool watching);
    QRect viewer() const { return m_viewer; }
    void setViewer(const QRect &viewer);
    bool guiding() const { return m_guiding; }
    QRect area() const { return m_area; }

signals:
    void changed();

protected:
    virtual QList<QRect> finderWindows() const;   // desktop coordinates, on screen, layer 0
    virtual QMargins reserved() const;            // menu bar and Dock
    void finderInFront(bool front);               // called by the NSWorkspace observer

private:
    void update(bool notify = false);

    QRect m_viewer;
    QRect m_area;
    bool m_watching = false;
    bool m_front = false;
    bool m_guiding = false;
    QTimer m_poll;
    // Runs while a guide that Finder has left is still shown.
    QTimer m_leave;
    void *m_observer = nullptr;
};
