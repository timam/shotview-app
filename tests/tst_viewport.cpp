#include "viewport.h"

#include <QTest>

class ViewportTest : public QObject
{
    Q_OBJECT

private slots:
    void idleDelay()
    {
        Viewport view;
        view.wake();
        view.setIdleDelay(600);
        QCOMPARE(view.controls(), Viewport::All);
        QTRY_COMPARE_WITH_TIMEOUT(view.controls(), Viewport::Hidden, 1000);
        view.setIdleDelay(100);
        QCOMPARE(view.idleDelay(), 500);
    }

    void fitAndRotate()
    {
        Viewport view;
        view.setSurface({1727, 997});
        view.setSource({240, 160});
        QCOMPARE(view.scale(), 1.);
        view.setSource({2000, 1333});
        const auto available = 997 - 88 - 78 - 10;
        QCOMPARE(view.scale(), available / 1333.);
        QCOMPARE(view.center().y(), 88 + available / 2.);
        view.setRotation(-90);
        QCOMPARE(view.scale(), available / 2000.);
        view.setImmersive(true);
        QCOMPARE(view.scale(), 997 / 2000.);
    }

    void nativeMenuLayout()
    {
        Viewport view;
        view.setSurface({1727, 997});
        view.setSource({2000, 1333});
        view.setNativeMenuInset(32);
        QCOMPARE(view.headerHeight(), 32);
        QCOMPARE(view.dockHeight(), 78);
        const QPointF center(863.5, 498.5);
        QCOMPARE(view.center(), center);
        QCOMPARE(view.scale(), (997 - 2 * 88) / 1333.);
        view.setFilmstrip(false);
        QCOMPARE(view.dockHeight(), 46);
        QCOMPARE(view.center(), center);
        QCOMPARE(view.scale(), (997 - 2 * 56) / 1333.);
        view.actualSize();
        view.pointerMoved({850, 0});
        QCOMPARE(view.controls(), Viewport::Hidden);
        view.pointerMoved({850, 990});
        QCOMPARE(view.controls(), Viewport::Bottom);
    }

    void aside()
    {
        Viewport view;
        view.setSurface({1728, 1117});
        view.setNativeMenuInset(32);
        view.setSource({3000, 2000});
        view.setAside({464, 0});
        QCOMPARE(view.scale(), (1728 - 48 - 464) / 3000.);
        QCOMPARE(view.center(), QPointF(48 + (1728 - 48 - 464) / 2., 1117 / 2.));
        // A tall photo and a small one share the wide one's center line.
        for (const QSize size : {QSize(2000, 3000), QSize(96, 48)}) {
            view.setSource(size);
            QCOMPARE(view.center(), QPointF(656, 1117 / 2.));
        }
        view.setSource({3000, 2000});
        view.setAside({0, 300});
        QCOMPARE(view.center(), QPointF(864, 32 + (1117 - 32 - 88 - 300) / 2.));
        // A zoomed photo stays in place when the room is given back.
        view.zoomBy(4, view.center());
        const auto center = view.center();
        view.setAside({});
        QCOMPARE(view.center(), center);
        view.fit();
        QCOMPARE(view.center(), QPointF(864, 1117 / 2.));
    }

    void narrowLayout()
    {
        Viewport view;
        view.setSurface({740, 800});
        QCOMPARE(view.dockHeight(), 116);
        view.setNativeMenuInset(12);
        QCOMPARE(view.dockHeight(), 116);
        view.setSource({1200, 2000});
        QCOMPARE(view.center(), QPointF(370, 400));
        QCOMPARE(view.scale(), (800 - 2 * 126) / 2000.);
        view.setFilmstrip(false);
        QCOMPARE(view.dockHeight(), 46);
        view.setFilmstrip(true);
        view.setSurface({740, 530});
        QCOMPARE(view.dockHeight(), 46);
    }

    void zoomToScreenHeight()
    {
        Viewport view;
        view.setSurface({1728, 1117});
        view.setNativeMenuInset(32);
        view.setSource({2000, 1333});
        const double fit = view.fitScale();
        const double full = 1117. / 1333;
        const double top = view.center().y() - 1333 * fit / 2;
        for (double fraction : {.5, .9, 1., .9, .5}) {
            const double scale = fit + fraction * (full - fit);
            view.zoomBy(scale / view.scale(), view.center());
            QVERIFY(qAbs(view.center().y() - 1333 * scale / 2 - top * (1 - fraction)) < 1e-6);
        }
    }

    void freeDrag()
    {
        Viewport view;
        view.setSurface({1100, 780});
        view.setNativeMenuInset(24);
        view.setSource({2000, 1200});
        const auto origin = view.center();
        const double fit = view.fitScale();
        view.panBy({125, -60});
        QCOMPARE(view.center(), origin + QPointF(125, -60));
        QCOMPARE(view.scale(), fit);
        QVERIFY(view.repositioned());
        QCOMPARE(view.controls(), Viewport::All);
        const QPointF anchor(640, 330);
        const auto pixel = (anchor - view.center()) / fit;
        view.zoomBy(1.5, anchor);
        QCOMPARE((anchor - view.center()) / view.scale(), pixel);
        const auto zoomCenter = view.center();
        view.panBy({-120, 90});
        QCOMPARE(view.center(), zoomCenter + QPointF(-120, 90));
        QCOMPARE(view.controls(), Viewport::Hidden);
        view.fit();
        QVERIFY(!view.repositioned());
        QCOMPARE(view.center(), origin);
        view.zoomBy(.5, origin);
        view.panBy({-40, 60});
        QCOMPARE(view.center(), origin + QPointF(-40, 60));
        view.setSource({200, 80});
        QCOMPARE(view.center(), origin);
        view.setRotation(90);
        view.panBy({-3000, 3000});
        QCOMPARE(view.center(), QPointF(8, 832 - view.dockHeight()));
        view.panBy({3000, -3000});
        QCOMPARE(view.center(), QPointF(1092, view.headerHeight() - 52));
        view.fit();
        QCOMPARE(view.center(), origin);
    }

    void cursorZoom()
    {
        Viewport view;
        view.setSurface({1000, 800});
        view.setSource({3000, 2000});
        view.actualSize();
        const QPointF anchor(720, 370);
        const auto pixel = anchor - view.center();
        view.zoomBy(1.25, anchor);
        QCOMPARE(view.scale(), 1.25);
        QCOMPARE((anchor - view.center()) / view.scale(), pixel);
        view.zoomBy(20, anchor);
        QCOMPARE(view.scale(), 5.);
        view.zoomBy(0.001, anchor);
        QCOMPARE(view.scale(), view.fitScale());
    }

    void zoomFromFit()
    {
        Viewport view;
        view.setSurface({1728, 1117});
        view.setNativeMenuInset(32);
        view.setSource({2000, 1333});
        const QPointF anchor(1123, 760);
        const auto origin = view.center();
        for (int rotation : {0, 90}) {
            view.setRotation(rotation);
            const auto pixel = (anchor - origin) / view.fitScale();
            for (double factor : {1.02, 1.12, 1.25, 2., 1.1}) {
                view.zoomBy(factor * view.fitScale() / view.scale(), anchor);
                QCOMPARE(view.center() + pixel * view.scale(), anchor);
            }
            view.fit();
            QCOMPARE(view.center(), origin);
        }
    }

    void overlayPreservesTransform()
    {
        Viewport view;
        view.setSurface({1727, 997});
        view.setSource({2000, 1333});
        view.zoomBy(.97 / view.fitScale(), {863.5, 498.5});
        QCOMPARE(view.controls(), Viewport::Hidden);
        for (int round = 0; round < 2; ++round) {
            const auto center = view.center();
            const QRectF bounds(center.x() - 970, center.y() - 1333 * .485, 1940, 1333 * .97);
            QVERIFY(bounds.contains(QRectF(0, 0, 1727, 997)));
            view.pointerMoved({0, 1});
            QCOMPARE(view.controls(), Viewport::Top);
            view.pointerMoved({1726, 997 - 78 - 18});
            QCOMPARE(view.controls(), Viewport::Bottom);
            // A small reversal at the reveal boundary should not flicker the controls.
            view.pointerMoved({1726, 997 - 78 - 19});
            QCOMPARE(view.controls(), Viewport::Bottom);
            view.pointerMoved({1726, 997 - 78 - 40});
            QCOMPARE(view.controls(), Viewport::Hidden);
            view.pointerMoved({1726, 997 - 78 - 19});
            QCOMPARE(view.controls(), Viewport::Hidden);
            view.pointerMoved({1, 400});
            QCOMPARE(view.controls(), Viewport::Hidden);
            view.pointerMoved({1726, 400});
            QCOMPARE(view.controls(), Viewport::Hidden);
            view.pointerMoved({800, 400});
            QCOMPARE(view.controls(), Viewport::Hidden);
            QCOMPARE(view.center(), center);
            QCOMPARE(view.scale(), .97);
            view.panBy({970. - center.x(), 80.});
            QCOMPARE(view.center().x(), 970.);
        }
        view.fit();
        QCOMPARE(view.controls(), Viewport::All);
        QCOMPARE(view.scale(), view.fitScale());
    }

    void idle()
    {
        Viewport view;
        view.setImmersive(true);
        QCOMPARE(view.controls(), Viewport::All);
        QTRY_COMPARE_WITH_TIMEOUT(view.controls(), Viewport::Hidden, 2500);
        view.setSource({2000, 1333});
        QCOMPARE(view.controls(), Viewport::Hidden);
        view.setPinned(true);
        QCOMPARE(view.controls(), Viewport::All);
        view.setPinned(false);
        view.pointerMoved({0, 0});
        QCOMPARE(view.controls(), Viewport::All);
    }
};

QTEST_GUILESS_MAIN(ViewportTest)
#include "tst_viewport.moc"
