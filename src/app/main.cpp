#include "app/viewersession.h"
#include "map/placemap.h"
#include "platform/desktop.h"
#include "platform/folderaccess.h"
#include "platform/singleinstance.h"
#ifdef Q_OS_MACOS
#include "platform/macos/defaultviewer.h"
#include "platform/macos/finderguide.h"
#include "platform/macos/hdr.h"
#include "platform/macos/openin.h"
#include "platform/macos/preferencesname.h"
#endif

#include <QColorSpace>
#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickImageProvider>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QScreen>
#include <QSurfaceFormat>

#ifdef Q_OS_WIN
QColorSpace monitorProfile(const QString &device);
#endif

int main(int argc, char **argv)
{
    auto format = QSurfaceFormat::defaultFormat();
#ifdef Q_OS_MACOS
    format.setColorSpace(QColorSpace::DisplayP3);
#else
    format.setColorSpace(QColorSpace::SRgb);
#endif
    QSurfaceFormat::setDefaultFormat(format);
    QQuickWindow::setDefaultAlphaBuffer(true);
    QGuiApplication app(argc, argv);
#ifdef Q_OS_MACOS
    PreferencesName preferencesName;
    app.installTranslator(&preferencesName);
    allowHdr();
#else
    // On macOS this would replace the bundle icon in the Dock.
    app.setWindowIcon(QIcon(":/qt/qml/ShotView/icons/mark.svg"));
#endif
    app.setOrganizationName("SyncShot");
    app.setApplicationName("ShotView");
    app.setApplicationVersion(SHOTVIEW_VERSION);

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addPositionalArgument("photo", "Open a local photo.", "[photo ...]");
    parser.process(app);
    const auto files = parser.positionalArguments();
    const QString path = files.isEmpty() ? QString() : QFileInfo(files.last()).absoluteFilePath();
    const QString directory = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (directory.isEmpty() || !QDir().mkpath(directory)) {
        qCritical("Cannot create ShotView's application data folder. Check its permissions.");
        return 1;
    }
    SingleInstance instance(directory);
    switch (instance.start(path)) {
    case SingleInstance::Failed:
        qCritical("Cannot contact ShotView. Close any running viewer and try again.");
        return 1;
    case SingleInstance::Forwarded:
        return 0;
    case SingleInstance::Primary:
        break;
    }

    ViewerSession session;
    PlaceMap placeMap;
    QVariantMap properties{{"session", QVariant::fromValue(&session)}, {"placeMap", QVariant::fromValue(&placeMap)}};
#ifdef Q_OS_MACOS
    DefaultViewer defaultViewer;
    properties.insert("defaultViewer", QVariant::fromValue(&defaultViewer));
    OpenIn openIn;
    properties.insert("openIn", QVariant::fromValue(&openIn));
    FinderGuide finderGuide;
    properties.insert("finderGuide", QVariant::fromValue(&finderGuide));
#endif
    QQmlApplicationEngine engine;
    engine.addImageProvider("photos", session.imageProvider());
    engine.addImageProvider("thumbnails", session.thumbnailProvider());
    engine.addImageProvider("map", placeMap.imageProvider());
#ifdef Q_OS_MACOS
    engine.addImageProvider("apps", new AppIconProvider);
#endif
    engine.setInitialProperties(properties);
    engine.loadFromModule("ShotView", "Main");
    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().value(0));
    if (!window)
        return 1;

    Desktop desktop(*window);
    QObject::connect(&session, &ViewerSession::closeRequested, window, &QWindow::close);
#ifdef Q_OS_MACOS
    QObject::connect(&session, &ViewerSession::folderAccessRequested, window, [&session, window](const QString &folder) {
        chooseFolderAccess(window, folder, [&session](const QUrl &allowed) { session.allowFolder(allowed); });
    });
#endif
    QObject::connect(&app, &QGuiApplication::applicationStateChanged, &session,
                     [&session](Qt::ApplicationState state) {
                         session.setActive(state == Qt::ApplicationActive);
                     });
    QObject::connect(&instance, &SingleInstance::openRequested, &desktop,
                     [&](const QString &file) {
                         if (!file.isEmpty())
                             session.openPath(file);
                         desktop.activate();
                     });
    if (path.isEmpty())
        session.restoreLastFolder();
    const auto followDock = [&] {
        desktop.setDockHidden(session.touring() || !session.path().isEmpty());
    };
    QObject::connect(&session, &ViewerSession::pathChanged, &desktop, followDock);
    QObject::connect(&session, &ViewerSession::touringChanged, &desktop, followDock);
    // A photo given at launch opens in ready(), so say so now and the Dock never shows first.
    desktop.setDockHidden(QFileInfo(path).isFile());
    desktop.show();
#ifdef Q_OS_MACOS
    if (showsHdr(window->screen())) {
        // shortcut: a window opened on an SDR display stays SDR on every display until ShotView restarts.
        prepareHdr(*window, [&session] { return session.showsHdr(); });
        const auto updateHdr = [&session](QScreen *screen) { session.setDisplayHdr(showsHdr(screen)); };
        QObject::connect(window, &QWindow::screenChanged, &session, updateHdr);
        updateHdr(window->screen());
    }
#endif
#ifdef Q_OS_WIN
    const auto updateProfile = [&session](QScreen *screen) {
        if (screen)
            session.setDisplayProfile(monitorProfile(screen->name()));
    };
    QObject::connect(window, &QWindow::screenChanged, &session, updateProfile);
    updateProfile(window->screen());
#endif
    session.setActive(app.applicationState() == Qt::ApplicationActive);
    instance.ready();
    followDock(); // a file that couldn't open leaves the start screen
    return app.exec();
}
