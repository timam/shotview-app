#ifdef __APPLE__
#import <AppKit/AppKit.h>
#endif

#include "platform/desktop.h"
#include "platform/singleinstance.h"
#include "platform/trash.h"
#include "viewerfixture.h"

#include <QFileInfo>
#include <QFileOpenEvent>
#include <QScreen>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QWindow>

#include <chrono>
#include <future>

class PlatformTest : public QObject
{
    Q_OBJECT

private slots:
    void startupKeepsLatestLocalRequest()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        SingleInstance instance(dir.path());
        QSignalSpy opens(&instance, &SingleInstance::openRequested);
        QCOMPARE(instance.start(dir.filePath("one.jpg")), SingleInstance::Primary);
        const auto latest = dir.filePath("two.jpg");
        QFileOpenEvent open(latest);
        QCoreApplication::sendEvent(qApp, &open);
        QFileOpenEvent remote(QUrl("https://example.invalid/private.jpg"));
        QCoreApplication::sendEvent(qApp, &remote);
        QVERIFY(opens.isEmpty());
        instance.ready();
        QCOMPARE(opens.size(), 1);
        QCOMPARE(opens.constFirst().constFirst().toString(), latest);
    }

    void forwardAndReopen()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const auto path = dir.filePath(QStringLiteral("summer \u2600 01.jpg"));
        {
            SingleInstance instance(dir.path());
            QCOMPARE(instance.start({}), SingleInstance::Primary);
            QSignalSpy opens(&instance, &SingleInstance::openRequested);
            auto forwarded = std::async(std::launch::async, [&] {
                SingleInstance secondary(dir.path());
                return secondary.start(path);
            });
            QTRY_VERIFY(forwarded.wait_for(std::chrono::seconds(0)) == std::future_status::ready);
            QCOMPARE(forwarded.get(), SingleInstance::Forwarded);
            instance.ready();
            QCOMPARE(opens.size(), 1);
            QCOMPARE(opens.constFirst().constFirst().toString(), path);
        }
        SingleInstance next(dir.path());
        QCOMPARE(next.start(path), SingleInstance::Primary);
    }

    void borderlessStartup()
    {
#ifdef Q_OS_MACOS
        const auto original = NSApp.presentationOptions;
#endif
        QWindow window;
        Desktop desktop(window);
        desktop.show();
        QVERIFY(window.isVisible());
        QVERIFY(window.flags().testFlag(Qt::FramelessWindowHint));
        QVERIFY(window.flags().testFlag(Qt::NoDropShadowWindowHint));
        QCOMPARE(window.geometry(), window.screen()->geometry());
        desktop.activate();
        QVERIFY(window.flags().testFlag(Qt::FramelessWindowHint));
#ifdef Q_OS_MACOS
        if (QGuiApplication::platformName() == "cocoa") {
            QTRY_VERIFY(NSApp.isActive);
            QCOMPARE(NSApp.presentationOptions, original); // the start screen leaves the Dock alone
            desktop.setDockHidden(true);
            QTRY_VERIFY(NSApp.currentSystemPresentationOptions & NSApplicationPresentationAutoHideDock);
            QVERIFY(NSApp.currentSystemPresentationOptions & NSApplicationPresentationAutoHideMenuBar);
            QVERIFY(!(NSApp.presentationOptions
                      & (NSApplicationPresentationHideDock | NSApplicationPresentationHideMenuBar)));
            desktop.setDockHidden(false); // the last photo went to the Trash
            QCOMPARE(NSApp.presentationOptions, original);
            desktop.setDockHidden(true); // closing the window restores it as well
        }
#endif
        window.close();
        QVERIFY(!window.isVisible());
#ifdef Q_OS_MACOS
        QCOMPARE(NSApp.presentationOptions, original);
#endif
    }

    void moveBetweenDisplays()
    {
        QWindow window;
        Desktop desktop(window);
        desktop.show();
        QTRY_VERIFY(window.isExposed());
        if (QGuiApplication::platformName() == "cocoa")
            QTRY_VERIFY(window.isActive());
        auto *start = window.screen();
        auto screens = start->virtualSiblings();
        screens.removeAll(start);
        screens.append(start);
        for (auto *screen : screens) {
            const QRect bounds = screen->geometry();
            qInfo() << "Testing overlay at" << bounds << "DPR" << screen->devicePixelRatio();
            window.setGeometry(bounds.adjusted(30, 40, -30, -40));
            QTRY_COMPARE(window.screen(), screen);
            // A window manager may restore the old frame after the display changes.
            window.setGeometry(bounds.adjusted(0, 0, -120, -80));
            QTRY_COMPARE_WITH_TIMEOUT(window.geometry(), bounds, 1500);
            QCOMPARE(window.frameGeometry(), bounds);
            QVERIFY(window.flags().testFlag(Qt::FramelessWindowHint));
        }
    }

    void openOnPointerDisplay()
    {
        const auto screens = QGuiApplication::screens();
        if (screens.size() < 2)
            QSKIP("Needs two displays");
        const auto home = QCursor::pos();
        QWindow window;
        Desktop desktop(window);
        desktop.show();
        for (auto *screen : screens + screens) {
            QCursor::setPos(screen->geometry().center());
            desktop.activate();
            QTRY_COMPARE(window.screen(), screen);
            QTRY_COMPARE(window.geometry(), screen->geometry());
        }
        QCursor::setPos(home);
    }

    void finderFreeArea()
    {
#ifdef Q_OS_MACOS
        const QRect viewer(0, 0, 1440, 900);
        const QMargins reserved(0, 32, 0, 90);
        const auto area = [&](QList<QRect> windows) {
            return FinderGuide::freeArea(viewer, reserved, windows);
        };
        QCOMPARE(area({}), QRect(24, 56, 1392, 730)); // everything but 24 at each side
        QCOMPARE(area({{270, 100, 900, 440}}), QRect(24, 564, 1392, 222)); // below
        QCOMPARE(area({{460, 340, 900, 440}}), QRect(24, 56, 1392, 260));  // moved down: above
        QCOMPARE(area({{520, 50, 880, 730}}), QRect(24, 56, 472, 730));    // beside
        QVERIFY(area({{20, 40, 1400, 760}}).isEmpty());                    // no room
        QCOMPARE(area({{2000, 100, 900, 440}}), area({}));                 // another display
        QCOMPARE(area({{270, 100, 900, 440}, {270, 100, 900, 440}}),
                 QRect(24, 564, 1392, 222)); // listed twice
        // A viewer on a second display answers in its own coordinates.
        QCOMPARE(FinderGuide::freeArea(viewer.translated(1440, 0), reserved, {{1710, 100, 900, 440}}),
                 QRect(24, 564, 1392, 222));
#else
        QSKIP("macOS only");
#endif
    }

    void finderGuide()
    {
#ifdef Q_OS_MACOS
        FakeFinderGuide guide;
        guide.setViewer({0, 0, 1440, 900});
        guide.finderInFront(true);
        QVERIFY(!guide.guiding()); // not on the start screen
        guide.setWatching(true);
        QVERIFY(guide.guiding()); // Finder was already in front
        guide.windows = {{270, 100, 900, 440}};
        QTRY_COMPARE(guide.area(), QRect(24, 564, 1392, 222));
        guide.windows = {{460, 340, 900, 440}};
        QTRY_COMPARE(guide.area(), QRect(24, 56, 1392, 260)); // follows the window
        guide.finderInFront(false);
        QVERIFY(guide.guiding()); // a click that ends it is not a click on the start screen
        QTRY_VERIFY(!guide.guiding());
        guide.finderInFront(true);
        guide.setWatching(false);
        QVERIFY(!guide.guiding());
        const int asked = guide.asked; // how often finderWindows() was called
        QTest::qWait(500);
        QCOMPARE(guide.asked, asked); // no polling
#else
        QSKIP("macOS only");
#endif
    }

    void finderGuideRoom()
    {
#ifdef Q_OS_MACOS
        FakeFinderGuide guide;
        guide.setViewer({1440, 0, 1440, 900});
        guide.setWatching(true);
        QTRY_COMPARE(guide.room(), QRect(0, 32, 1440, 778)); // in the viewer's coordinates
        // While ShotView hides the Dock, macOS doesn't say where it is.
        guide.hidden = true;
        guide.margins = {};
        guide.readReserved();
        QTest::qWait(50);
        QCOMPARE(guide.room(), QRect(0, 32, 1440, 778));
        guide.finderInFront(true);
        QCOMPARE(guide.area(), QRect(24, 56, 1392, 730)); // the words beside Finder too
        guide.finderInFront(false);
        // The Dock comes back right after the start screen, in the same turn.
        guide.setWatching(false);
        guide.setWatching(true);
        guide.hidden = false;
        guide.margins = {80, 32, 0, 0};
        QTRY_COMPARE(guide.room(), QRect(80, 32, 1360, 868));
        guide.margins = {0, 24, 0, 4};
        guide.setViewer({0, 0, 1440, 900});
        QTRY_COMPARE(guide.room(), QRect(0, 24, 1440, 872));
        // A Dock that comes back only with ShotView in front is read then.
        guide.hidden = true;
        guide.margins = {0, 24, 0, 90};
        guide.readReserved();
        QTest::qWait(50);
        guide.hidden = false;
        emit qGuiApp->applicationStateChanged(Qt::ApplicationActive);
        QTRY_COMPARE(guide.room(), QRect(0, 24, 1440, 786));
        // On no screen, the last margins stay.
        guide.offScreen = true;
        guide.readReserved();
        QTest::qWait(50);
        QCOMPARE(guide.room(), QRect(0, 24, 1440, 786));
#else
        QSKIP("macOS only");
#endif
    }

    void rejectNonFiles()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QString error;
        QVERIFY(!moveToTrash(dir.path(), &error));
        QVERIFY(!error.isEmpty());
        QVERIFY(QFileInfo::exists(dir.path()));
        QVERIFY(!moveToTrash(dir.filePath("missing.jpg"), &error));
    }
};

QTEST_MAIN(PlatformTest)
#include "tst_platform.moc"
