#include <algorithm>
#ifdef __APPLE__
#import <AppKit/AppKit.h>
#endif

#include "viewerfixture.h"
#include "core/viewport.h"
#include "platform/desktop.h"
#ifdef Q_OS_MACOS
#include "platform/macos/preferencesname.h"
#endif
#include <QQmlComponent>
#include <QQuickItem>
#include <QNativeGestureEvent>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QElapsedTimer>
#include <QColorSpace>
#include <QSurfaceFormat>
#include <memory>

class ViewerTest : public QObject
{
    Q_OBJECT
private slots:
    void photoLoading()
    {
        QQuickWindow window;
        QQmlEngine engine;
        QQmlComponent component(&engine, QUrl::fromLocalFile(
            QStringLiteral(SAMPLE_DIR "/../../src/ui/PhotoLoading.qml")));
        QVERIFY2(component.isReady(), qPrintable(component.errorString()));
        std::unique_ptr<QObject> object(component.createWithInitialProperties(
            {{"waiting", false}, {"animate", true}}));
        auto *dots = qobject_cast<QQuickItem *>(object.get());
        QVERIFY(dots);
        dots->setParentItem(window.contentItem());
        window.show();
        QVERIFY(!dots->isVisible());

        dots->setProperty("waiting", true);
        QVERIFY(!dots->isVisible());
        dots->setProperty("waiting", false);
        QTest::qWait(200);
        QVERIFY(!dots->isVisible());

        dots->setProperty("waiting", true);
        QTRY_VERIFY_WITH_TIMEOUT(dots->isVisible(), 1000);
        QTRY_VERIFY(dots->property("phase").toReal() > 0);
        dots->setProperty("waiting", false);
        QVERIFY(!dots->isVisible());

        dots->setProperty("animate", false);
        dots->setProperty("waiting", true);
        QTRY_VERIFY_WITH_TIMEOUT(dots->isVisible(), 1000);
        const auto phase = dots->property("phase");
        QTest::qWait(80);
        QCOMPARE(dots->property("phase"), phase);
        QCOMPARE(dots->opacity(), 1.0);
    }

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

    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        qmlRegisterType<Viewport>("ShotView", 1, 0, "Viewport");
#ifdef Q_OS_MACOS
        QCoreApplication::installTranslator(new PreferencesName(qApp));
#endif
    }

    void settingsApply()
    {
        ViewerSession session;
        QQmlApplicationEngine engine;
        auto *window = loadViewer(engine, session);
        QVERIFY(window);
        const auto *stage = window->findChild<QQuickItem *>("photoStage");
        auto *view = window->findChild<Viewport *>();
        QVERIFY(stage && view);

        session.setDim(40);
        QTRY_VERIFY(qAbs(stage->property("color").value<QColor>().alphaF() - .4) < .005);
        session.setHideControlsAfter(1);
        QCOMPARE(view->idleDelay(), 1000);
        session.setFilmstripOnOpen(false);
        emit session.viewerRequested();
        QVERIFY(!window->property("strip").toBool());
        session.setFilmstripOnOpen(true);
        session.setHideControlsAfter(2);
        session.setDim(86);
    }

    void stripFitsSmallFolders()
    {
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        for (const char *name : {"IMG_2841.jpg", "IMG_2842.jpg", "IMG_2843.jpg"})
            QVERIFY(QFile::copy(QDir(SAMPLE_DIR).absoluteFilePath(name), folder.filePath(name)));
        ViewerSession session;
        QQmlApplicationEngine engine;
        auto *window = loadViewer(engine, session);
        QVERIFY(window);
        window->show();
        session.openPath(folder.filePath("IMG_2841.jpg"));
        QTRY_COMPARE(session.count(), 3);
        QTRY_VERIFY(!session.busy());
        auto *view = window->findChild<Viewport *>();
        const auto *film = window->findChild<QQuickItem *>("filmstrip");
        const auto *previous = window->findChild<QQuickItem *>("previousPhoto");
        const auto *next = window->findChild<QQuickItem *>("nextPhoto");
        QVERIFY(view && film && previous && next);
        view->wake();
        // Three photos make a three-thumbnail strip with the arrows against it.
        QTRY_COMPARE(film->width(), 3 * film->property("stride").toReal());
        QCOMPARE(film->property("contentX").toReal(), 0.0);
        const auto filmRect = film->mapRectToScene(film->boundingRect());
        QVERIFY(filmRect.left() - previous->mapRectToScene(previous->boundingRect()).right() < 20);
        QVERIFY(next->mapRectToScene(next->boundingRect()).left() - filmRect.right() < 20);
        session.select(2);
        QTRY_VERIFY(!session.busy());
        QCOMPARE(film->property("contentX").toReal(), 0.0);
    }

    void scrollChangesPhoto()
    {
        ViewerSession session;
        QQmlApplicationEngine engine;
        auto *window = loadViewer(engine, session);
        QVERIFY(window);
        window->show();
        auto *view = window->findChild<Viewport *>();
        QVERIFY(view);
        session.openPath(QDir(SAMPLE_DIR).absoluteFilePath("IMG_2845.jpg"));
        QTRY_COMPARE(session.index(), 4);
        QTRY_VERIFY(!session.busy());
        const auto center = view->center().toPoint();

        session.setScrollChangesPhoto(false);
        QTest::wheelEvent(window, center, {0, -120});
        QVERIFY(view->scale() < view->fitScale());
        QCOMPARE(session.index(), 4);

        view->fit();
        session.setScrollChangesPhoto(true);
        QTest::wheelEvent(window, center, {}, {0, -25});
        QCOMPARE(session.index(), 4);
        QTest::wheelEvent(window, center, {}, {0, -35});
        QCOMPARE(session.index(), 5);
        QTRY_VERIFY(!session.busy());
        QCOMPARE(view->scale(), view->fitScale());

        view->actualSize();
        const auto zoom = view->scale();
        QTest::wheelEvent(window, center, {0, 120});
        QVERIFY(view->scale() > zoom);
        QCOMPARE(session.index(), 5);
        session.setScrollChangesPhoto(false);
    }

    void menuKeysActOnce()
    {
#ifndef Q_OS_MACOS
        QSKIP("macOS native menu");
#endif
        ViewerSession session;
        QQmlApplicationEngine engine;
        auto *window = loadViewer(engine, session);
        QVERIFY(window);
        window->show();
        session.openPath(QDir(SAMPLE_DIR).absoluteFilePath("IMG_2845.jpg"));
        QTRY_COMPARE(session.index(), 4);
        QTRY_VERIFY(!session.busy());

        QTest::keyClick(window, Qt::Key_G);
        QVERIFY(window->property("grid").toBool());
        QTest::keyClick(window, Qt::Key_G);
        QVERIFY(!window->property("grid").toBool());
        const auto *stage = window->findChild<QQuickItem *>("photoStage");
        QVERIFY(stage);
        QTest::keyClick(window, Qt::Key_Space);
        QVERIFY(session.playing());
        // A slideshow plays on solid black.
        QTRY_COMPARE(stage->property("color").value<QColor>(), QColor(Qt::black));
        QTest::keyClick(window, Qt::Key_Space);
        QVERIFY(!session.playing());
        QTRY_VERIFY(stage->property("color").value<QColor>() != QColor(Qt::black));
        QTest::keyClick(window, Qt::Key_Right);
        QCOMPARE(session.index(), 5);
    }

    void arrowsPanWhenZoomed()
    {
        ViewerSession session;
        QQmlApplicationEngine engine;
        auto *window = loadViewer(engine, session);
        QVERIFY(window);
        window->show();
        auto *view = window->findChild<Viewport *>();
        QVERIFY(view);
        session.openPath(QDir(SAMPLE_DIR).absoluteFilePath("IMG_2845.jpg"));
        QTRY_COMPARE(session.index(), 4);
        QTRY_VERIFY(!session.busy());
        view->actualSize();
        const auto center = view->center();
        QTest::keyClick(window, Qt::Key_Right);
        QCOMPARE(session.index(), 4);
        QVERIFY(view->center().x() < center.x());
    }

    void navigation()
    {
        ViewerSession session;
        QQmlApplicationEngine engine;
        QSignalSpy warnings(&engine, &QQmlEngine::warnings);
        auto *window = loadViewer(engine, session);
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
        const auto *loading = window->findChild<QQuickItem *>("photoLoading");
        QVERIFY(loading && !loading->isVisible());
        const auto *film = window->findChild<QQuickItem *>("filmstrip");
        const auto *play = window->findChild<QQuickItem *>("slideshowButton");
        QVERIFY(photo && film && play);
        QTRY_COMPARE(photo->mapToScene(photo->boundingRect().center()), stage->boundingRect().center());
        const auto *header = window->findChild<QQuickItem *>("viewerHeader");

        // Play, share, favorite and close float on the photo with no shade behind them.
        QVERIFY(!window->findChild<QQuickItem *>("playShade") && !window->findChild<QQuickItem *>("closeShade"));
        // The bottom row has no file name.
        QVERIFY(header && !window->findChild<QQuickItem *>("photoName"));
        view->wake();
        // The bottom row has no position counter.
        QVERIFY(!window->findChild<QQuickItem *>("photoDetails"));
        const auto *strip = window->findChild<QQuickItem *>("filmstrip");
        QVERIFY(strip);
#ifdef Q_OS_MACOS
        QVERIFY(window->property("menuBar").value<QQuickItem *>());
        QVERIFY(!header->isVisible());
        if (QGuiApplication::platformName() == "cocoa") {
            NSMenu *menus = NSApp.mainMenu;
            NSMenu *application = [menus itemAtIndex:0].submenu;
            QVERIFY(![application itemAtIndex:0].hidden);
            QVERIFY([[application itemAtIndex:0].title hasPrefix:@"About "]);
            // macOS renames this item whenever it gets the menu, unless the title keeps it from that.
            NSApp.mainMenu = nil;
            NSApp.mainMenu = menus;
            QVERIFY([application itemWithTitle:@"Preferences\u2060…"]);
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
            // A strip that scrolls keeps the selection centered; one that fits the folder stays put.
            const qreal expected = film->property("scrolls").toBool()
                ? film->width() / 2
                : session.index() * film->property("stride").toReal() + center.x();
            QTRY_COMPARE_WITH_TIMEOUT(tile->mapToItem(film, center).x(), expected, 700);
            // Previous and next sit at the filmstrip's ends, or below it on narrow windows.
            const auto *step = window->findChild<QQuickItem *>("previousPhoto");
            const auto *next = window->findChild<QQuickItem *>("nextPhoto");
            QVERIFY(step && next);
            // The row places them a frame after the filmstrip appears or changes width.
            const double gap = window->width() <= 740 ? 4 : film->width() + 16;
            QTRY_COMPARE(next->mapToScene({0, 0}).x() - step->mapToScene({step->width(), 0}).x(), gap);
            const auto playCenter = step->mapToScene(step->boundingRect().center());
            const auto stepRect = step->mapRectToScene(step->boundingRect());
            const auto nextRect = next->mapRectToScene(next->boundingRect());
            const auto filmRect = strip->mapRectToScene(strip->boundingRect());
            if (window->width() <= 740) {
                QVERIFY(filmRect.bottom() < playCenter.y() - step->height() / 2);
            } else {
                QCOMPARE(filmRect.center().y(), playCenter.y());
                QVERIFY(stepRect.right() <= filmRect.left() && filmRect.left() - stepRect.right() < 20);
                QVERIFY(nextRect.left() >= filmRect.right() && nextRect.left() - filmRect.right() < 20);
            }
            QVERIFY(view->dockHeight() <= 116);
            const auto *selected = tile->property("background").value<QQuickItem *>();
            QVERIFY(selected);
            const qreal stride = tile->width();
            QVERIFY(selected->width() > stride);
            const auto *frame = selected->findChild<QQuickItem *>("photoFrame");
            QVERIFY(frame && frame->isVisible());
            QTRY_COMPARE(frame->property("status").toInt(), 1); // Image.Ready
            const int neighbors = film->property("neighbors").toInt();
            for (const int direction : {-1, 1}) {
                for (int i = 1; i <= neighbors; ++i) {
                    const int index = session.index() + direction * i;
                    if (index < 0 || index >= session.count())
                        break;
                    const auto itemAt = [&] {
                        QQuickItem *found = nullptr;
                        QMetaObject::invokeMethod(const_cast<QQuickItem *>(film), "itemAtIndex", qReturnArg(found), index);
                        return found;
                    };
                    QTRY_VERIFY(itemAt());
                    const auto *item = itemAt();
                    QCOMPARE(item->x(), tile->x() + direction * i * stride);
                    const auto *frame = item->property("background").value<QQuickItem *>();
                    QVERIFY(frame && item->isVisible());
                    // A moving strip can pass under the pointer during navigation.
                    if (item->property("lift").toReal() == 0) {
                        QVERIFY(frame->width() < stride);
                        QVERIFY(frame->width() < selected->width());
                    }
                }
            }
            QVERIFY(fitGap() >= 8);
        };
        QTest::mouseMove(window, view->center().toPoint());
        const auto currentLift = [&] {
            const auto *item = film->property("currentItem").value<QQuickItem *>();
            return item ? item->property("lift").toReal() : -1.;
        };
        QTRY_COMPARE(currentLift(), 0.);
        checkStrip();
        if (QGuiApplication::platformName() == "offscreen") {
            for (const int width : {1280, 940, 740, 440, 1727}) {
                view->wake();
                window->resize(width, 997);
                QTRY_COMPARE(view->surface(), QSize(width, 997));
                QTRY_COMPARE(photo->width(), view->fitScale() * view->source().width());
                checkStrip();
            }
        }
        const auto captureStrip = [&](const QString &name) {
            if (!qEnvironmentVariableIsSet("SHOTVIEW_CAPTURE"))
                return;
            QTest::qWait(200);
            const auto frame = window->grabWindow();
            const int height = qRound(160 * window->devicePixelRatio());
            QVERIFY(frame.copy(0, frame.height() - height, frame.width(), height).save(name));
        };
        if (qEnvironmentVariableIsSet("SHOTVIEW_CAPTURE")) {
            session.select(3);
            QTRY_VERIFY(!session.busy());
            checkStrip();
            captureStrip("bottom-row.png");
        }
        session.select(6);
        QTRY_VERIFY(!session.busy());
        checkStrip();
        captureStrip("filmstrip.png");
        QTest::keyClick(window, Qt::Key_T);
        QVERIFY(!film->isVisible());
        QVERIFY(play->isVisible());
        QTest::keyClick(window, Qt::Key_T);
        checkStrip();
        // The bottom row has no zoom control; play sits in the top-left corner.
        QVERIFY(!window->findChild<QQuickItem *>("zoomButton"));
        QVERIFY(play->mapToScene({0, 0}).x() < window->width() / 4.);
        QVERIFY(play->mapToScene({0, 0}).y() < film->mapToScene({0, 0}).y() / 4);
#ifdef Q_OS_MACOS
        // Share sits just right of play, on the same line.
        const auto *share = window->findChild<QQuickItem *>("shareButton");
        QVERIFY(share && share->isVisible());
        for (const char *name : {"slideshowButton", "favoriteButton", "closeButton", "previousPhoto", "nextPhoto"})
            QCOMPARE(window->findChild<QQuickItem *>(name)->property("glyphSize"),
                     share->property("glyphSize"));
        QVERIFY(share->mapToScene({0, 0}).x() >= play->mapToScene({play->width(), 0}).x());
        QVERIFY(share->mapToScene({0, 0}).x() - play->mapToScene({play->width(), 0}).x() < 12);
        QCOMPARE(share->mapRectToScene(share->boundingRect()).center().y(),
                 play->mapRectToScene(play->boundingRect()).center().y());
#endif
        const auto *nextButton = window->findChild<QQuickItem *>("nextPhoto");
        QVERIFY(nextButton);
        QTest::mouseMove(window, nextButton->mapToScene(nextButton->boundingRect().center()).toPoint());
        const auto *hint = nextButton->findChild<QQuickItem *>("hintBubble");
        QVERIFY(hint);
        QTRY_VERIFY_WITH_TIMEOUT(hint->isVisible() && hint->window(), 1200);
        QVERIFY(hint->mapToScene({0, hint->height()}).y() < film->mapToScene({0, 0}).y());
        captureStrip("step-hint.png");
        QTRY_VERIFY_WITH_TIMEOUT(!film->isVisible(), 3000);
        QVERIFY(!hint->isVisible() || !hint->window());
        QTest::mouseMove(window, view->center().toPoint());
        QTRY_VERIFY(film->isVisible());
        for (const int direction : {-1, 1}) {
            const auto name = direction < 0 ? "previousPhoto" : "nextPhoto";
            const auto buttons = window->findChildren<QQuickItem *>(name);
            QCOMPARE(buttons.size(), 1);
            const auto *button = buttons.first();
            QCOMPARE(button->parentItem(), nextButton->parentItem());
            const int before = session.index();
            const auto point = button->mapToScene(button->boundingRect().center()).toPoint();
            const auto *background = button->property("background").value<QQuickItem *>();
            QVERIFY(background);
            QTest::mouseMove(window, point);
            QTRY_VERIFY(button->property("hovered").toBool());
            QCOMPARE(background->property("color").value<QColor>().alpha(), 0);
            QTest::mousePress(window, Qt::LeftButton, {}, point);
            QCOMPARE(background->property("color").value<QColor>().alpha(), 0);
            QTest::mouseRelease(window, Qt::LeftButton, {}, point);
            QTRY_COMPARE(session.index(), before + direction);
            QTRY_VERIFY(!session.busy());
        }
        const auto fittedWidth = photo->width();
        const qreal fullWidth = view->source().width();
        QTest::keyClick(window, Qt::Key_1);
        QTRY_COMPARE(view->scale(), 1.);
        QCOMPARE(view->controls(), Viewport::Hidden);
        if (!session.reducedMotion())
            QTRY_VERIFY(photo->width() > fittedWidth && photo->width() < fullWidth);
        QTRY_COMPARE(photo->width(), fullWidth);
        QTRY_VERIFY(!film->isVisible());
        // The close button fades with the other controls.
        QTRY_VERIFY(!window->findChild<QQuickItem *>("closeButton")->isVisible());
        QTest::keyClick(window, Qt::Key_0);
        QTRY_COMPARE(view->scale(), view->fitScale());
        if (!session.reducedMotion())
            QTRY_VERIFY(photo->width() < fullWidth && photo->width() > fittedWidth);
        QTRY_COMPARE(photo->width(), fittedWidth);

        // A burst of wheel ticks should keep moving forward as the gesture settles.
        QList<qreal> widths;
        const auto trace = connect(photo, &QQuickItem::widthChanged, this, [&] {
            widths.append(photo->width());
        });
        const auto pos = view->center();
        for (int i = 0; i < 4; ++i) {
            QTest::wheelEvent(window, pos, {0, 120});
            QTest::qWait(70);
        }
        QTRY_COMPARE(photo->width(), view->scale() * fullWidth);
        disconnect(trace);
        QVERIFY(std::is_sorted(widths.cbegin(), widths.cend()));
        QTest::keyClick(window, Qt::Key_0);
        QTRY_COMPARE(photo->width(), fittedWidth);

        // Update geometry on each trackpad event without waiting for an animation frame.
        for (int delta : {12, 18, -8, -30}) {
            QTest::wheelEvent(window, pos, {}, {0, delta});
            if (delta > 0)
                QVERIFY(view->scale() > view->fitScale());
            QCOMPARE(photo->width(), view->scale() * fullWidth);
        }
        QCOMPARE(view->scale(), view->fitScale());

        // A continuous zoom crossing into the filmstrip must not wake it or select a photo.
        // Start high enough that the enlarged image reaches under the strip for the return scroll.
        const auto zoomStart = photo->mapToScene({photo->width() / 2, photo->height() / 4}).toPoint();
        const auto stripPoint = film->mapToScene(film->boundingRect().center()).toPoint();
        QTest::mouseMove(window, zoomStart);
        QTest::wheelEvent(window, zoomStart, {0, 120});
        const auto firstStep = view->scale();
        QVERIFY(firstStep > view->fitScale());
        QVERIFY(firstStep < 1.2 * view->fitScale());
        QTest::mouseMove(window, stripPoint);
        QCOMPARE(view->controls(), Viewport::Hidden);
        QTest::wheelEvent(window, stripPoint, {0, 120});
        QVERIFY(view->scale() > firstStep);
        QCOMPARE(session.index(), 6);
        QTRY_COMPARE(photo->width(), view->scale() * fullWidth);
        // Finish zooming out over the strip, even as the controls start to reappear.
        QVERIFY(photo->contains(photo->mapFromScene(stripPoint)));
        for (int i = 0; i < 3; ++i)
            QTest::wheelEvent(window, stripPoint, {0, -120});
        QTRY_VERIFY(film->isVisible());
        QTest::wheelEvent(window, stripPoint, {0, -120});
        QCOMPARE(session.index(), 6);
        QVERIFY(view->scale() < view->fitScale());
        QTest::keyClick(window, Qt::Key_0);
        QTRY_COMPARE(photo->width(), fittedWidth);
        const auto playPoint = play->mapToScene(play->boundingRect().center()).toPoint();
        QTest::mouseClick(window, Qt::LeftButton, {}, playPoint);
        QVERIFY(session.playing());
        QTest::mouseClick(window, Qt::LeftButton, {}, playPoint);
        QVERIFY(!session.playing());
        const auto center = film->mapToScene(film->boundingRect().center()).toPoint();
        // The current photo sits mid-strip only when the strip scrolls; aim at it wherever it is.
        const auto currentPoint = [&] {
            const auto *item = film->property("currentItem").value<QQuickItem *>();
            return item->mapToScene(item->boundingRect().center()).toPoint();
        };
        QTest::mouseMove(window, currentPoint());
        QTRY_COMPARE_WITH_TIMEOUT(currentLift(), 1., 700);
        QCOMPARE(session.index(), 6);
        const auto *lifted = film->property("currentItem").value<QQuickItem *>();
        QVERIFY(lifted);
        const auto *border = lifted->property("background").value<QQuickItem *>();
        QVERIFY(border && border->width() > lifted->width() * 1.3);
        QVERIFY(border->mapToScene({0, 0}).y() > photo->mapToScene({0, photo->height()}).y());
        checkStrip();
        captureStrip("hover.png");
        // A new scroll starting on the filmstrip should navigate normally.
        QTest::wheelEvent(window, center, {0, -120});
        QTRY_COMPARE(session.index(), 7);
        session.select(11);
        QTRY_VERIFY(!session.busy());
        QCOMPARE(session.fileName(), "IMG_2852.jpg");
        QTRY_VERIFY(film->isVisible() && photo->isVisible());
        checkStrip();
        // The whole strip should fade even while the pointer rests on the current photo.
        QTRY_VERIFY_WITH_TIMEOUT(!film->isVisible(), 3000);
        QCOMPARE(view->controls(), Viewport::Hidden);
        QTest::mouseMove(window, currentPoint() + QPoint(6, 0));
        QTRY_VERIFY(film->isVisible());
        QTRY_COMPARE_WITH_TIMEOUT(currentLift(), 1., 700);
        const auto next = currentPoint() + QPoint(film->property("stride").toInt(), 0);
        QTest::mousePress(window, Qt::LeftButton, {}, next);
        QVERIFY(view->pinned());
        QTest::mouseRelease(window, Qt::LeftButton, {}, next);
        QTRY_VERIFY(!view->pinned());
        QTRY_COMPARE(session.index(), 12);
        QTRY_VERIFY(!session.busy());
        checkStrip();
        QTest::mouseMove(window, view->center().toPoint());
        QTRY_COMPARE_WITH_TIMEOUT(currentLift(), 0., 700);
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
        QTRY_COMPARE(photo->width(), view->scale() * view->source().width());
        if (qEnvironmentVariableIsSet("SHOTVIEW_CAPTURE"))
            QVERIFY(window->grabWindow().save("zoom.png"));
        // Reveal the controls over the bright sky of the sample sunset.
        view->zoomBy(2.5, view->center());
        view->panBy({0, (view->scale() * view->source().height() - window->height()) / 2});
        // Pointing at the bottom row reveals just the dock.
        QTest::mouseMove(window, nextButton->mapToScene(nextButton->boundingRect().center()).toPoint());
        QTRY_COMPARE(view->controls(), Viewport::Bottom);
        captureStrip("zoom-controls.png");
        QTest::keyClick(window, Qt::Key_0);
        QTRY_COMPARE(view->scale(), view->fitScale());
        QTest::qWait(450);
        if (qEnvironmentVariableIsSet("SHOTVIEW_CAPTURE"))
            QVERIFY(window->grabWindow().save("fit.png"));
        QTest::keyClick(window, Qt::Key_Right);
        QTRY_COMPARE(session.index(), 5);
        QTRY_VERIFY(!session.busy());
        // Track one photo pixel through an off-center pinch, including the first small steps.
        const auto *trackpad = QTest::createTouchDevice(QInputDevice::DeviceType::TouchPad);
        QPointF anchor = QPoint(qRound(window->width() * .65), qRound(window->height() * .68));
        const auto gesture = [&](Qt::NativeGestureType type, double delta = 0.) {
            QNativeGestureEvent event(type, trackpad, 2, anchor, anchor,
                                      window->mapToGlobal(anchor), delta, {});
            QCoreApplication::sendEvent(window, &event);
        };
        const auto pinchTo = [&](double scale) {
            gesture(Qt::ZoomNativeGesture, scale / view->scale() - 1.);
        };
        const auto source = view->source();
        const auto initialScale = view->fitScale();
        QTRY_COMPARE(photo->width(), source.width() * initialScale);
        const auto pixel = photo->mapFromScene(anchor) / initialScale;
        gesture(Qt::BeginNativeGesture);
        for (double factor : {1.02, 1.08, 1.2, 1.5, 2., 1.3, 1.02}) {
            pinchTo(initialScale * factor);
            QCOMPARE(photo->width(), source.width() * initialScale * factor);
            const auto mapped = photo->mapToScene(pixel * (photo->width() / source.width()));
            QVERIFY(QLineF(mapped, anchor).length() < .1);
        }
        pinchTo(initialScale);
        gesture(Qt::EndNativeGesture);
        QTRY_COMPARE(photo->width(), source.width() * initialScale);
        QTRY_COMPARE(photo->mapToScene(photo->boundingRect().center()), stage->boundingRect().center());

        // A centered pinch should fill the screen and return through fit without flashing.
        anchor = stage->boundingRect().center();
        gesture(Qt::BeginNativeGesture);
        pinchTo((window->height() - 10.) / source.height());
        QTRY_COMPARE(photo->height(), window->height() - 10.);
        QVERIFY(photo->y() > 0);
        QVERIFY(photo->y() + photo->height() < window->height());
        const double cover = std::max(double(window->width()) / source.width(),
                                      double(window->height()) / source.height());
        pinchTo(cover * 1.01);
        QTRY_VERIFY(photo->mapRectToScene(photo->boundingRect()).contains(stage->boundingRect()));
        QTRY_VERIFY(!film->isVisible());
        for (double factor : {.9995, 1.0005, .9995}) {
            pinchTo(factor * view->fitScale());
            QVERIFY(!film->isEnabled());
        }
        gesture(Qt::EndNativeGesture);
        QTRY_VERIFY(film->isVisible());
        QCOMPARE(view->scale(), view->fitScale());
        QTRY_COMPARE(photo->width(), source.width() * view->fitScale());
        const auto start = view->center();
        const auto stripCenter = film->mapToScene(film->boundingRect().center());
        const auto from = start.toPoint();
        const auto to = from + QPoint(210, 55);
        QTest::mousePress(window, Qt::LeftButton, {}, from);
        QTest::mouseMove(window, from + QPoint(45, 5));
        QTest::mouseMove(window, to);
        QTest::mouseRelease(window, Qt::LeftButton, {}, to);
        QCOMPARE(session.index(), 5);
        QCOMPARE(view->center(), start + (to - from));
        QCOMPARE(view->scale(), view->fitScale());
        QCOMPARE(film->mapToScene(film->boundingRect().center()), stripCenter);
        QCOMPARE(play->mapToScene(play->boundingRect().center()).toPoint(), playPoint);
        if (qEnvironmentVariableIsSet("SHOTVIEW_CAPTURE"))
            QVERIFY(window->grabWindow().save("drag.png"));
        QTest::keyClick(window, Qt::Key_0);
        QCOMPARE(view->center(), start);

        auto *touch = QTest::createTouchDevice();
        QTest::touchEvent(window, touch).press(0, from, window);
        QTest::touchEvent(window, touch).move(0, from + QPoint(45, 5), window);
        QTest::touchEvent(window, touch).move(0, to, window);
        QTest::touchEvent(window, touch).release(0, to, window);
        QTRY_COMPARE(session.index(), 4);
        QTest::keyClick(window, Qt::Key_G);
        QTRY_VERIFY(window->property("grid").toBool());
        session.openPath(QDir(SAMPLE_DIR).absoluteFilePath("IMG_2845.jpg"));
        QTRY_VERIFY(!window->property("grid").toBool());
        QTRY_COMPARE(session.count(), 13);
        QTest::keyClick(window, Qt::Key_G);
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!window->property("grid").toBool());
        if (qEnvironmentVariableIsSet("SHOTVIEW_BENCHMARK")) {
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
        auto *closeButton = window->findChild<QQuickItem *>("closeButton");
        QVERIFY(closeButton);
        const auto closePoint = closeButton->mapToScene(closeButton->boundingRect().center()).toPoint();
        QTest::mouseMove(window, closePoint);
        QTRY_VERIFY(closeButton->isVisible());
        // The favorite star sits just left of close, on the same row.
        auto *star = window->findChild<QQuickItem *>("favoriteButton");
        QVERIFY(star && star->isVisible());
        // The row lays out again once the fading bar is visible; wait for it.
        const auto starRect = [&] { return star->mapRectToScene(star->boundingRect()); };
        const auto closeRect = closeButton->mapRectToScene(closeButton->boundingRect());
        QTRY_VERIFY(starRect().right() <= closeRect.left() && closeRect.left() - starRect().right() < 12);
        QCOMPARE(starRect().center().y(), closeRect.center().y());
        const bool liked = session.favorite();
        QTest::mouseClick(window, Qt::LeftButton, {}, starRect().center().toPoint());
        QTRY_COMPARE(session.favorite(), !liked);
        QTest::mouseClick(window, Qt::LeftButton, {}, starRect().center().toPoint());
        QTRY_COMPARE(session.favorite(), liked);
        QTest::mouseMove(window, closePoint);
        QTest::mouseClick(window, Qt::LeftButton, {}, closePoint);
        QCOMPARE(close.count(), 1);
        QTest::keyClick(window, Qt::Key_Escape);
        QCOMPARE(close.count(), 2);
        QCOMPARE(warnings.size(), 0);
    }
};
QTEST_MAIN(ViewerTest)
#include "tst_viewer.moc"
