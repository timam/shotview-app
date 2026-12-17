#include "viewport.h"

#include <QTest>

class ViewportTest : public QObject
{
    Q_OBJECT

private slots:
    void fitAndRotate()
    {
        Viewport view;
        view.setSurface({1727, 997});
        view.setSource({240, 160});
        QCOMPARE(view.scale(), 1.);
        view.setSource({2000, 1333});
        const auto available = 997 - 88 - 112 - 16;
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
        const double withHeader = view.scale();
        view.setNativeMenuInset(32);
        QCOMPARE(view.headerHeight(), 32);
        QCOMPARE(view.dockHeight(), 136);
        QVERIFY(view.scale() > withHeader);
        view.setFilmstrip(false);
        QCOMPARE(view.dockHeight(), 86);
        view.actualSize();
        view.pointerMoved({850, 0});
        QCOMPARE(view.controls(), Viewport::Hidden);
        view.pointerMoved({850, 990});
        QCOMPARE(view.controls(), Viewport::Bottom);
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
            view.pointerMoved({1726, 997 - 112 - 18});
            QCOMPARE(view.controls(), Viewport::Bottom);
            view.pointerMoved({1, 400});
            QCOMPARE(view.controls(), Viewport::Hidden);
            view.pointerMoved({1726, 400});
            QCOMPARE(view.controls(), Viewport::Hidden);
            view.pointerMoved({800, 400});
            QCOMPARE(view.controls(), Viewport::Hidden);
            QCOMPARE(view.center(), center);
            QCOMPARE(view.scale(), .97);
            view.panBy({3000, 4000});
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
