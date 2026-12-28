#ifdef __APPLE__
#import <AppKit/AppKit.h>
#endif

#include "platform/desktop.h"
#include "platform/singleinstance.h"
#include "platform/trash.h"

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
            desktop.setPhotoOpen(true);
            QTRY_VERIFY(NSApp.currentSystemPresentationOptions & NSApplicationPresentationAutoHideDock);
            QVERIFY(NSApp.currentSystemPresentationOptions & NSApplicationPresentationAutoHideMenuBar);
            QVERIFY(!(NSApp.presentationOptions
                      & (NSApplicationPresentationHideDock | NSApplicationPresentationHideMenuBar)));
            desktop.setPhotoOpen(false); // the last photo went to the Trash
            QCOMPARE(NSApp.presentationOptions, original);
            desktop.setPhotoOpen(true); // closing the window restores it as well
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
