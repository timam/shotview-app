#include "app/viewersession.h"
#include "core/viewport.h"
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
        window->resize(1727,997);
        window->show();
        session.openPath(QDir(SAMPLE_DIR).absoluteFilePath("IMG_2845.jpg"));
        QTRY_COMPARE(session.count(), 13);
        QTRY_VERIFY(!session.busy());
        QCOMPARE(session.index(), 4);
        auto *view = window->findChild<Viewport *>();
        QVERIFY(view);
        QTRY_COMPARE(view->source(), QSize(2000,1333));
        view->zoomBy(.97 / view->scale(), view->center());
        QCOMPARE(view->controls(), Viewport::Hidden);
        QTest::qWait(250);
        if (qEnvironmentVariableIsSet("VSHOT_CAPTURE"))
            QVERIFY(window->grabWindow().save("zoom.png"));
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
