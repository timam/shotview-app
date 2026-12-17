#ifdef __APPLE__
#import <AppKit/AppKit.h>
#endif

#include "app/viewersession.h"
#include "core/viewport.h"
#include "platform/desktop.h"
#include <QQuickItem>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>
#include <QDir>
#include <QElapsedTimer>
#include <QColorSpace>
#include <QSurfaceFormat>

class ViewerTest : public QObject
{
    Q_OBJECT
private slots:
    void displayConversion()
    {
        QImage image(1, 1, QImage::Format_RGB32);
        image.setColorSpace(QColorSpace::SRgb);
        image.fill(Qt::red);
        const auto result = displayImage(image, QColorSpace::DisplayP3);
        QCOMPARE(result.colorSpace(), QColorSpace(QColorSpace::DisplayP3));
        const auto red = result.pixelColor(0, 0);
        QVERIFY(qAbs(red.red() - 234) < 3 && qAbs(red.green() - 51) < 3);
    }

    void navigation()
    {
        QStandardPaths::setTestModeEnabled(true);
        qmlRegisterType<Viewport>("VShot", 1, 0, "Viewport");
        ViewerSession session;
        QQmlApplicationEngine engine;
        auto paths = engine.importPathList();
        paths.removeAll(QCoreApplication::applicationDirPath());
        engine.setImportPathList(paths);
        engine.addImageProvider("photos", session.imageProvider());
        engine.setInitialProperties({{"session", QVariant::fromValue<QObject *>(&session)}});
        QSignalSpy warnings(&engine, &QQmlEngine::warnings);
        engine.load(QUrl::fromLocalFile(QStringLiteral(SAMPLE_DIR "/../..") + "/src/ui/Main.qml"));
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window);
        Desktop desktop(*window);
        if (QGuiApplication::platformName() == "cocoa") {
            desktop.show();
            QTRY_VERIFY(window->isActive());
        } else {
            window->resize(1727, 997);
            window->show();
        }
        session.openPath(QDir(SAMPLE_DIR).absoluteFilePath("IMG_2845.jpg"));
        QTRY_COMPARE(session.count(), 13);
        QTRY_VERIFY(!session.busy());
        QCOMPARE(session.index(), 4);
        const auto *stage = window->findChild<QQuickItem *>("photoStage");
        QVERIFY(stage);
        QCOMPARE(stage->mapToScene({0, 0}), QPointF(0, 0));
        QCOMPARE(stage->size(), QSizeF(window->size()));
        auto *view = window->findChild<Viewport *>();
        QVERIFY(view);
        QTRY_COMPARE(view->source(), QSize(2000,1333));
        const auto *photo = window->findChild<QQuickItem *>("mainPhoto");
        const auto *film = window->findChild<QQuickItem *>("filmstrip");
        const auto *play = window->findChild<QQuickItem *>("slideshowButton");
        QVERIFY(photo && film && play);
        const auto *header = window->findChild<QQuickItem *>("viewerHeader");
        const auto *caption = window->findChild<QQuickItem *>("photoCaption");
        QVERIFY(header && caption);
#ifdef Q_OS_MACOS
        QVERIFY(window->property("menuBar").value<QQuickItem *>());
        QVERIFY(!header->isVisible());
        QTRY_VERIFY(caption->isVisible());
        QVERIFY(caption->property("text").toString().contains(session.fileName()));
        const auto *position = window->findChild<QQuickItem *>("photoPosition");
        QVERIFY(position && position->isVisible());
        QCOMPARE(position->property("text").toString(), QStringLiteral("5 / 13"));
        QCOMPARE(caption->mapToScene(caption->boundingRect().center()).y(),
                 play->mapToScene(play->boundingRect().center()).y());
        QVERIFY(photo->mapToScene({0, photo->height()}).y() < caption->mapToScene({0, 0}).y());
        if (QGuiApplication::platformName() == "cocoa") {
            NSMenu *menus = NSApp.mainMenu;
            NSMenu *application = [menus itemAtIndex:0].submenu;
            QVERIFY(![application itemAtIndex:0].hidden);
            QVERIFY([[application itemAtIndex:0].title hasPrefix:@"About "]);
            QVERIFY([application itemWithTitle:@"Preferences..."] || [application itemWithTitle:@"Settings…"]);
            NSMenu *file = [menus itemWithTitle:@"File"].submenu;
            QVERIFY([file itemWithTitle:@"Open Photo…"]);
            QVERIFY([file itemWithTitle:@"Recent Folders"].submenu.numberOfItems >= 3);
            QVERIFY([[menus itemWithTitle:@"Photo"].submenu itemWithTitle:@"Rotate Right"]);
            QVERIFY([[menus itemWithTitle:@"Help"].submenu itemWithTitle:@"Keyboard Shortcuts"]);
            NSMenu *viewMenu = [menus itemWithTitle:@"View"].submenu;
            QVERIFY([viewMenu itemWithTitle:@"Grid View"]);
            [viewMenu performActionForItemAtIndex:[viewMenu indexOfItemWithTitle:@"Grid View"]];
            QTRY_VERIFY(window->property("grid").toBool());
            QTest::keyClick(window, Qt::Key_Escape);
            QTRY_VERIFY(!window->property("grid").toBool());
        }
#else
        QTRY_VERIFY(header->isVisible());
        QVERIFY(!caption->isVisible());
#endif
        const auto fitGap = [&] {
            return film->mapToScene({0, 0}).y() - photo->mapToScene({0, photo->height()}).y();
        };
        QTRY_VERIFY(fitGap() >= 8);
        const auto checkStrip = [&] {
            QTRY_COMPARE_WITH_TIMEOUT(film->property("currentIndex").toInt(), session.index(), 700);
            QTRY_VERIFY(film->property("currentItem").value<QQuickItem *>());
            const auto *tile = film->property("currentItem").value<QQuickItem *>();
            QCOMPARE(tile->property("index").toInt(), session.index());
            const auto center = tile->boundingRect().center();
            QTRY_COMPARE_WITH_TIMEOUT(tile->mapToItem(film, center).x(), film->width() / 2, 700);
            const auto playCenter = play->mapToScene(play->boundingRect().center());
            QCOMPARE(qRound(playCenter.x()), qRound(window->width() / 2.));
            QVERIFY(playCenter.y() - play->height() / 2 > film->mapToScene({0, film->height()}).y());
            QVERIFY(view->dockHeight() <= 96);
#ifdef Q_OS_MACOS
            QVERIFY(caption->mapToScene({0, 0}).x() >= 0);
            QVERIFY(position->mapToScene({position->width(), 0}).x() <= window->width());
#endif
            const auto *content = tile->parentItem();
            const auto *selected = tile->property("background").value<QQuickItem *>();
            QVERIFY(selected);
            const qreal stride = tile->width() + film->property("spacing").toReal();
            const int neighbors = film->property("neighbors").toInt();
            for (const int direction : {-1, 1}) {
                qreal previous = selected->width();
                for (int i = 1; i <= neighbors; ++i) {
                    const int index = session.index() + direction * i;
                    if (index < 0 || index >= session.count())
                        break;
                    const auto x = tile->x() + center.x() + direction * i * stride;
                    const auto *item = content->childAt(x, center.y());
                    QVERIFY(item);
                    const auto *frame = item->property("background").value<QQuickItem *>();
                    QVERIFY(frame && frame->width() <= previous);
                    if (i <= 3)
                        QVERIFY(frame->width() < previous);
                    QVERIFY((previous + frame->width()) / 2 < stride);
                    previous = frame->width();
                }
            }
            QVERIFY(fitGap() >= 8);
        };
        QTest::mouseMove(window, view->center().toPoint());
        QTRY_COMPARE(film->property("reveal").toReal(), 0.);
        checkStrip();
        if (QGuiApplication::platformName() == "offscreen") {
            for (const int width : {1280, 940, 740, 440, 1727}) {
                window->resize(width, 997);
                QTest::qWait(50);
                checkStrip();
            }
        }
        const auto captureStrip = [&](const QString &name) {
            if (!qEnvironmentVariableIsSet("VSHOT_CAPTURE"))
                return;
            QTest::qWait(200);
            const auto frame = window->grabWindow();
            const int height = qRound(160 * window->devicePixelRatio());
            QVERIFY(frame.copy(0, frame.height() - height, frame.width(), height).save(name));
        };
        session.select(6);
        QTRY_VERIFY(!session.busy());
        checkStrip();
        captureStrip("filmstrip.png");
        const auto *fitButton = window->findChild<QQuickItem *>("fitButton");
        QVERIFY(fitButton);
        QTest::mouseMove(window, fitButton->mapToScene(fitButton->boundingRect().center()).toPoint());
        const auto *hint = fitButton->findChild<QQuickItem *>("hintBubble");
        QVERIFY(hint);
        QTRY_VERIFY_WITH_TIMEOUT(hint->isVisible() && hint->window(), 1200);
        QVERIFY(hint->mapToScene({0, hint->height()}).y() < film->mapToScene({0, 0}).y());
        captureStrip("fit-hint.png");
        QTRY_VERIFY_WITH_TIMEOUT(!film->isVisible(), 3000);
        QVERIFY(!hint->isVisible() || !hint->window());
        QTest::mouseMove(window, view->center().toPoint());
        QTRY_VERIFY(film->isVisible());
        for (const int direction : {-1, 1}) {
            const auto name = direction < 0 ? "previousPhoto" : "nextPhoto";
            const auto buttons = window->findChildren<QQuickItem *>(name);
            QCOMPARE(buttons.size(), 1);
            const auto *button = buttons.first();
            QCOMPARE(button->parentItem(), play->parentItem());
            const int before = session.index();
            QTest::mouseClick(window, Qt::LeftButton, {},
                              button->mapToScene(button->boundingRect().center()).toPoint());
            QTRY_COMPARE(session.index(), before + direction);
            QTRY_VERIFY(!session.busy());
        }
        const auto playPoint = play->mapToScene(play->boundingRect().center()).toPoint();
        QTest::mouseClick(window, Qt::LeftButton, {}, playPoint);
        QVERIFY(session.playing());
        QTest::mouseClick(window, Qt::LeftButton, {}, playPoint);
        QVERIFY(!session.playing());
        const auto center = film->mapToScene(film->boundingRect().center()).toPoint();
        QTest::mouseMove(window, center);
        QTRY_COMPARE_WITH_TIMEOUT(film->property("reveal").toReal(), 1., 700);
        QCOMPARE(session.index(), 6);
        checkStrip();
        captureStrip("hover.png");
        session.select(11);
        QTRY_VERIFY(!session.busy());
        QCOMPARE(session.fileName(), "IMG_2852.jpg");
        QTRY_VERIFY(film->isVisible() && photo->isVisible());
        checkStrip();
        // The whole strip should fade even while the pointer rests on the current photo.
        QTRY_VERIFY_WITH_TIMEOUT(!film->isVisible(), 3000);
        QCOMPARE(view->controls(), Viewport::Hidden);
        QTest::mouseMove(window, center + QPoint(6, 0));
        QTRY_VERIFY(film->isVisible());
        QTRY_COMPARE_WITH_TIMEOUT(film->property("reveal").toReal(), 1., 700);
        const auto next = center + QPoint(film->property("stride").toInt(), 0);
        QTest::mousePress(window, Qt::LeftButton, {}, next);
        QVERIFY(view->pinned());
        QTest::mouseRelease(window, Qt::LeftButton, {}, next);
        QTRY_VERIFY(!view->pinned());
        QTRY_COMPARE(session.index(), 12);
        QTRY_VERIFY(!session.busy());
        checkStrip();
        QTest::mouseMove(window, view->center().toPoint());
        QTRY_COMPARE_WITH_TIMEOUT(film->property("reveal").toReal(), 0., 700);
        QTRY_VERIFY_WITH_TIMEOUT(!film->isVisible(), 3000);
        session.select(4);
        QTRY_VERIFY(!session.busy());
        QTRY_VERIFY(stage->hasActiveFocus());
        const auto fit = view->fitScale();
        QTest::keyClick(window, Qt::Key_F);
        QVERIFY(view->fitScale() > fit);
        QVERIFY(window->flags().testFlag(Qt::FramelessWindowHint));
        QTest::keyClick(window, Qt::Key_F);
        QCOMPARE(view->fitScale(), fit);
        QVERIFY(window->flags().testFlag(Qt::FramelessWindowHint));
        view->zoomBy(.97 / view->scale(), view->center());
        QCOMPARE(view->controls(), Viewport::Hidden);
        QTest::qWait(250);
        if (qEnvironmentVariableIsSet("VSHOT_CAPTURE"))
            QVERIFY(window->grabWindow().save("zoom.png"));
        // Reveal the controls over the bright sky of the sample sunset.
        view->zoomBy(2.5, view->center());
        view->panBy({0, 3000});
        QTest::mouseMove(window, playPoint);
        QTRY_COMPARE(view->controls(), Viewport::Bottom);
        captureStrip("zoom-controls.png");
        QTest::keyClick(window, Qt::Key_0);
        QTRY_COMPARE(view->scale(), view->fitScale());
        QTest::qWait(450);
        if (qEnvironmentVariableIsSet("VSHOT_CAPTURE"))
            QVERIFY(window->grabWindow().save("fit.png"));
        QTest::keyClick(window, Qt::Key_Right);
        QTRY_COMPARE(session.index(), 5);
        QTRY_VERIFY(!session.busy());
        QTest::mousePress(window, Qt::LeftButton, {}, {600, 450});
        QTest::mouseMove(window, {720, 455});
        QTest::mouseMove(window, {810, 455});
        QTest::mouseRelease(window, Qt::LeftButton, {}, {820, 455});
        QTRY_COMPARE(session.index(), 4);
        QTest::keyClick(window, Qt::Key_G);
        QTRY_VERIFY(window->property("grid").toBool());
        session.openPath(QDir(SAMPLE_DIR).absoluteFilePath("IMG_2845.jpg"));
        QTRY_VERIFY(!window->property("grid").toBool());
        QTRY_COMPARE(session.count(), 13);
        QTest::keyClick(window, Qt::Key_G);
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!window->property("grid").toBool());
        if (qEnvironmentVariableIsSet("VSHOT_BENCHMARK")) {
            // Include scene rendering, but exclude monitor scanout.
            QList<qint64> opens, transitions;
            QElapsedTimer clock;
            for (int i = 0; i < 30; ++i) {
                clock.start();
                session.openPath(QDir(SAMPLE_DIR).absoluteFilePath("IMG_2845.jpg"));
                QVERIFY(QTest::qWaitFor([&] { return !session.busy(); }));
                QVERIFY(!window->grabWindow().isNull());
                opens << clock.elapsed();
                QTRY_COMPARE(session.count(), 13);
            }
            for (int i = 0; i < 100; ++i) {
                clock.start();
                session.step(i % 2 ? -1 : 1);
                QVERIFY(QTest::qWaitFor([&] { return !session.busy(); }));
                QVERIFY(!window->grabWindow().isNull());
                transitions << clock.elapsed();
            }
            std::sort(opens.begin(), opens.end());
            std::sort(transitions.begin(), transitions.end());
            qInfo() << "Warm open p95 (ms)" << opens.at(28)
                    << "Navigation p95 (ms)" << transitions.at(94);
        }
        QSignalSpy close(&session, &ViewerSession::closeRequested);
        QTest::keyClick(window, Qt::Key_Escape);
        QCOMPARE(close.count(), 1);
        QCOMPARE(warnings.size(), 0);
    }
};
QTEST_MAIN(ViewerTest)
#include "tst_viewer.moc"
