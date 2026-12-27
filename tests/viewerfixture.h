#pragma once

#include "app/viewersession.h"
#ifdef Q_OS_MACOS
#include "platform/macos/openin.h"
#endif
#include <QQmlApplicationEngine>
#include <QQuickWindow>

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
