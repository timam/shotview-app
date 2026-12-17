#include "app/viewersession.h"
#include <QTemporaryDir>
#include <QTest>
#include <QImageReader>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QSettings>

class SessionTest : public QObject
{
    Q_OBJECT
    QTemporaryDir folder;
    QString path(const QString &name) { return folder.filePath(name); }
private slots:
    void initTestCase()
    {
        QCoreApplication::setApplicationName("VShotSessionTest");
        QStandardPaths::setTestModeEnabled(true);
        QSettings().clear();
        QVERIFY(folder.isValid());
        QVERIFY(QDir(folder.path()).mkdir("nested"));
        for (auto name : {"img10.jpg", "img2.jpg", "nested/sub.jpg", "img1.jpg"})
            QVERIFY(QFile::copy(QStringLiteral(SAMPLE_DIR "/IMG_2845.jpg"), path(name)));
    }

#ifdef Q_OS_MACOS
    void recentFolders()
    {
        ViewerSession session;
        session.openPath(path("img1.jpg"));
        session.openPath(path("nested/sub.jpg"));
        session.openRecentFolder(folder.path());
        QCOMPARE(session.recentFolders(), QStringList({folder.path(), path("nested")}));
        ViewerSession reopened;
        QCOMPARE(reopened.recentFolders(), session.recentFolders());
        reopened.clearRecentFolders();
        QVERIFY(reopened.recentFolders().isEmpty());
    }
#endif

    void selectionAndPlayback()
    {
        ViewerSession s;
        s.openPath(path("img2.jpg"));
        QCOMPARE(s.fileName(), "img2.jpg");
        QTRY_COMPARE(s.count(), 3);
        QCOMPARE(s.index(), 1);
        s.step(1);
        s.step(1);
        QCOMPARE(s.fileName(), "img10.jpg");
        s.step(-1);
        s.step(-1);
        s.step(-1);
        QCOMPARE(s.fileName(), "img1.jpg");
        QTRY_VERIFY(!s.busy());
        QVERIFY2(s.error().isEmpty(), qPrintable(s.error()));
        QCOMPARE(s.imageSize(), QSize(2000,1333));
        s.rotate(90);
        QCOMPARE(s.rotation(), 90);
        s.step(1);
        QCOMPARE(s.rotation(), 0);
        s.step(-1);
        QCOMPARE(s.rotation(), 90);
        s.togglePlay();
        QVERIFY(s.playing());
        s.setActive(false);
        QVERIFY(!s.playing());
    }

    void persistentFavorites()
    {
        {
            ViewerSession s;
            s.openPath(path("img10.jpg"));
            s.toggleFavorite();
            QVERIFY2(s.favorite(), qPrintable(s.error()));
        }
        ViewerSession s;
        s.openPath(path("img10.jpg"));
        QVERIFY(s.favorite());
        s.toggleFavorites();
        QTRY_VERIFY(s.favoritesOnly() && s.count() == 1);
        s.toggleFavorite();
        QTRY_COMPARE(s.count(), 0);
        s.toggleFavorites();
        QTRY_COMPARE(s.count(), 3);
    }

    void rapidOpenAndFailure()
    {
        ViewerSession s;
        s.openPath(path("img1.jpg"));
        s.openPath(path("nested/sub.jpg"));
        QTRY_VERIFY(!s.busy() && !s.imageSource().isEmpty());
        QCOMPARE(s.fileName(), "sub.jpg");
        QCOMPARE(s.count(), 1);
        s.openPath(path("missing.jpg"));
        QTRY_VERIFY(!s.error().isEmpty());
        QCOMPARE(s.fileName(), "missing.jpg");
        QVERIFY(s.imageSource().isEmpty());
    }

    void rescanProtectsReplacement()
    {
        QTemporaryDir dir;
        const auto file = dir.filePath("original.jpg");
        QVERIFY(QFile::copy(path("img1.jpg"), file));
        ViewerSession s;
        s.openPath(file);
        QTRY_VERIFY(!s.busy());
        s.rotate(90);
        QImage replacement(40, 20, QImage::Format_RGB32);
        replacement.fill(Qt::blue);
        QVERIFY(replacement.save(file));
        QSignalSpy scan(&s, &QAbstractItemModel::modelReset);
        s.setSortMode(1);
        QTRY_VERIFY(!scan.isEmpty());
        s.save();
        QVERIFY(!s.error().isEmpty());
        QCOMPARE(QImageReader(file).transformation(), QImageIOHandler::TransformationNone);
        s.setSortMode(0);
    }

    void largeFolder()
    {
        QTemporaryDir dir;
        QImage tile(12, 12, QImage::Format_RGB32);
        tile.fill(Qt::blue);
        QVERIFY(tile.save(dir.filePath("0.jpg")));
        for (int i = 1; i < 1000; ++i)
            QVERIFY(QFile::copy(dir.filePath("0.jpg"), dir.filePath(QString::number(i) + ".jpg")));
        ViewerSession session;
        session.setSortMode(0);
        session.openPath(dir.filePath("850.jpg"));
        QCOMPARE(session.fileName(), "850.jpg");
        QTRY_COMPARE_WITH_TIMEOUT(session.count(), 1000, 15000);
        QCOMPARE(session.index(), 850);
        for (int i = 0; i < 60; ++i)
            session.step(i < 30 ? -1 : 1);
        QTRY_VERIFY(!session.busy());
        QCOMPARE(session.fileName(), "850.jpg");
        QCOMPARE(session.imageSize(), QSize(12, 12));
    }

    void largeImage()
    {
        QTemporaryDir dir;
        const auto file = dir.filePath("48mp.jpg");
        {
            QImage image(8000, 6000, QImage::Format_RGB32);
            image.fill(Qt::yellow);
            QVERIFY(image.save(file));
        }
        ViewerSession session;
        std::unique_ptr<QQuickImageProvider> provider(session.imageProvider());
        session.openPath(file);
        QTRY_VERIFY_WITH_TIMEOUT(!session.busy(), 15000);
        QCOMPARE(session.imageSize(), QSize(8000, 6000));
        session.zoomed(true);
        QTRY_VERIFY_WITH_TIMEOUT(!session.busy(), 15000);
        QCOMPARE(provider->requestImage("current/test", nullptr, {}).size(), session.imageSize());
    }

    void groupedTarget()
    {
        QVERIFY(QFile::copy(path("img2.jpg"),path("img2.cr2")));
        ViewerSession s;
        s.setGroupRaw(true);
        s.openPath(path("img2.jpg"));
        QTRY_VERIFY(s.paired());
        QCOMPARE(s.count(), 3);
        s.switchPair();
        QCOMPARE(s.fileName(), "img2.cr2");
        s.switchPair();
        QCOMPARE(s.fileName(), "img2.jpg");
        s.setGroupRaw(false);
        QTRY_COMPARE(s.count(), 4);
    }
};
QTEST_GUILESS_MAIN(SessionTest)
#include "tst_session.moc"
