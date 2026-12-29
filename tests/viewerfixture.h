#pragma once

#include "app/viewersession.h"
#ifdef Q_OS_MACOS
#include "platform/macos/finderguide.h"
#include "platform/macos/openin.h"
#endif
#include <QQmlApplicationEngine>
#include <QQuickWindow>

#ifdef Q_OS_MACOS
// Says where Finder's windows are, without the real Finder or screen.
class FakeFinderGuide : public FinderGuide
{
public:
    explicit FakeFinderGuide(QObject *parent = nullptr) : FinderGuide(parent, false) {}
    using FinderGuide::finderInFront;
    using FinderGuide::readReserved;
    QList<QRect> windows;
    QMargins margins{0, 32, 0, 90};
    bool hidden = false; // the Dock, by ShotView
    mutable int asked = 0;

protected:
    QList<QRect> finderWindows() const override
    {
        ++asked;
        return windows;
    }
    QMargins reserved() const override { return margins; }
    bool dockHidden() const override { return hidden; }
};
#endif

inline QQuickWindow *loadViewer(QQmlApplicationEngine &engine, ViewerSession &session)
{
    auto paths = engine.importPathList();
    paths.removeAll(QCoreApplication::applicationDirPath());
    engine.setImportPathList(paths);
    engine.addImageProvider("photos", session.imageProvider());
    engine.addImageProvider("thumbnails", session.thumbnailProvider());
#ifdef Q_OS_MACOS
    engine.addImageProvider("apps", new AppIconProvider);
#endif
    engine.setInitialProperties({{"session", QVariant::fromValue<QObject *>(&session)}});
    engine.load(QUrl::fromLocalFile(QStringLiteral(SAMPLE_DIR "/../../src/ui/Main.qml")));
    return qobject_cast<QQuickWindow *>(engine.rootObjects().value(0));
}
