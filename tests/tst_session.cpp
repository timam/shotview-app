#include "app/viewersession.h"
#include "imaging/cameras.h"
#include "models/photoprovider.h"
#include "rawfixture.h"
#include <QTemporaryDir>
#include <QScopeGuard>
#include <QTest>
#include <QImageReader>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QSemaphore>
#include <QSettings>
#include <QThreadPool>
#include <QClipboard>
#include <QMimeData>
#include <QOperatingSystemVersion>
#include <atomic>
#include <thread>
#include <vector>

#ifdef Q_OS_MACOS
// Replaces Qt's call only for the code linked into this test, so nothing reaches the real Trash.
bool QFile::moveToTrash(const QString &fileName, QString *pathInTrash)
{
    static QTemporaryDir trash;
    const auto place = trash.filePath(QFileInfo(fileName).fileName());
    if (pathInTrash)
        *pathInTrash = place;
    return QFile::rename(fileName, place);
}
#endif

// While it lives, no folder is read.
class FoldersWait
{
    QThreadPool *pool = QThreadPool::globalInstance();
    int threads = pool->maxThreadCount();
    QSemaphore answer;

public:
    FoldersWait()
    {
        pool->waitForDone();
        pool->setMaxThreadCount(1);
        pool->start([this] { answer.acquire(); });
    }
    ~FoldersWait()
    {
        answer.release();
        pool->waitForDone();
        pool->setMaxThreadCount(threads);
    }
};

class SessionTest : public QObject
{
    Q_OBJECT
    QTemporaryDir folder;
    QString path(const QString &name) { return folder.filePath(name); }
private slots:
    void initTestCase()
    {
        QCoreApplication::setApplicationName("ShotViewSessionTest");
        QStandardPaths::setTestModeEnabled(true);
        QSettings().clear();
        QVERIFY(folder.isValid());
        QVERIFY(QDir(folder.path()).mkdir("nested"));
        for (auto name : {"img10.jpg", "img2.jpg", "nested/sub.jpg", "img1.jpg"})
            QVERIFY(QFile::copy(QStringLiteral(SAMPLE_DIR "/IMG_2845.jpg"), path(name)));
    }

    // Keep this first: it covers the first sort in the process.
    void overlappingFirstScans()
    {
        std::atomic<int> ready = 0;
        std::vector<std::thread> scans;
        for (int i = 0; i < 8; ++i) {
            scans.emplace_back([&] {
                ++ready;
                while (ready < 8)
                    std::this_thread::yield();
                scanFolder(folder.path(), 0, true, false, {});
            });
        }
        for (auto &scan : scans)
            scan.join();
        QCOMPARE(scanFolder(folder.path(), 0, true, false, {}).size(), 3);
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

    void onePhotoOpensItsWholeFolder()
    {
        ViewerSession session;
        session.openPath(path("img2.jpg"));
        QVERIFY(session.folderPending());
        QCOMPARE(session.count(), 1);
        QTRY_VERIFY(!session.folderPending());
        QCOMPARE(session.count(), 3);
        QCOMPARE(session.fileName(), "img2.jpg");

        // Only an opened photo waits. Reading a folder of one again must not take its filmstrip away.
        session.openPath(path("nested/sub.jpg"));
        QTRY_VERIFY(!session.folderPending());
        QCOMPARE(session.count(), 1);
        session.toggleFavorites();
        QVERIFY(session.folderReading() && !session.folderPending());
    }

    void anotherPhotoOfTheFolderKeepsTheAlbum()
    {
        QTemporaryDir album;
        for (auto name : {"a.jpg", "b.jpg", "b.cr3"})
            QVERIFY(QFile::copy(QStringLiteral(SAMPLE_DIR "/IMG_2845.jpg"), album.filePath(name)));
        ViewerSession session;
        session.setGroupRaw(true);
        const auto cleanup = qScopeGuard([&] { session.setGroupRaw(false); });
        session.openPath(album.filePath("b.jpg"));
        QTRY_COMPARE(session.count(), 2);
        QTRY_VERIFY(!session.busy() && !session.imageSource().isEmpty());
        const auto size = session.imageSize();
        session.rotate(90);
        session.openPath(album.filePath("a.jpg"));
        QTRY_VERIFY(!session.folderReading());

        // Another app replaces the photo meanwhile.
        QImage other(40, 20, QImage::Format_RGB32);
        other.fill(Qt::blue);
        QVERIFY(QFile::remove(album.filePath("b.jpg")) && other.save(album.filePath("b.jpg")));
        {
            const FoldersWait wait;
            session.openPath(album.filePath("b.jpg"));
            QVERIFY(session.folderReading() && !session.folderPending());
            QCOMPARE(session.count(), 2);
            QCOMPARE(session.fileName(), "b.jpg");
            QCOMPARE(session.pair(), "JPEG");
            QCOMPARE(session.rotation(), 0);
            QTRY_COMPARE(session.imageSize(), QSize(40, 20));
            QVERIFY(size != session.imageSize());
        }
        // The folder is still read again.
        QVERIFY(QFile::copy(album.filePath("a.jpg"), album.filePath("c.jpg")));
        session.openPath(album.filePath("a.jpg"));
        QTRY_COMPARE(session.count(), 3);

        // Another app may be replacing the opened photo just while the folder is read.
        {
            const FoldersWait wait;
            session.openPath(album.filePath("b.jpg"));
            QVERIFY(QFile::remove(album.filePath("b.jpg")));
        }
        QTRY_VERIFY(!session.folderReading());
        QCOMPARE(session.fileName(), "b.jpg");
    }

#ifdef Q_OS_MACOS
    void unreadableFolderKeepsTheAlbum()
    {
        QTemporaryDir album;
        for (auto name : {"a.jpg", "b.jpg", "c.jpg"})
            QVERIFY(QFile::copy(QStringLiteral(SAMPLE_DIR "/IMG_2845.jpg"), album.filePath(name)));
        const auto all = QFile::permissions(album.path());
        const auto unlock = qScopeGuard([&] { QFile::setPermissions(album.path(), all); });
        ViewerSession session;
        session.openPath(album.filePath("b.jpg"));
        QTRY_COMPARE(session.count(), 3);
        session.toggleFavorite();

        QVERIFY(QFile::setPermissions(album.path(), QFile::ExeOwner));
        session.setSortMode(1);
        QTRY_VERIFY(!session.folderReading());
        session.setSortMode(0);
        QTRY_VERIFY(!session.folderReading());
        QCOMPARE(session.count(), 3);
        session.toggleFavorites();
        QTRY_VERIFY(!session.folderReading());
        QCOMPARE(session.count(), 3);
        QVERIFY(!session.favoritesOnly()); // All three still show.

        QVERIFY(QFile::setPermissions(album.path(), all));
        session.toggleFavorites();
        QTRY_COMPARE(session.count(), 1);
        QVERIFY(QFile::setPermissions(album.path(), QFile::ExeOwner));
        session.toggleFavorites();
        QTRY_VERIFY(!session.folderReading());
        QCOMPARE(session.count(), 1);
        QVERIFY(session.favoritesOnly()); // Only favorites still show.
        QCOMPARE(session.fileName(), "b.jpg");
        QVERIFY(session.error().isEmpty());
        session.toggleFavorite();
    }

    void trashWhileTheFolderIsRead()
    {
        for (const bool alone : {false, true}) {
            QTemporaryDir album;
            QVERIFY(QFile::copy(QStringLiteral(SAMPLE_DIR "/IMG_2845.jpg"), album.filePath("b.jpg")));
            if (!alone)
                QVERIFY(QFile::copy(QStringLiteral(SAMPLE_DIR "/IMG_2845.jpg"), album.filePath("a.jpg")));
            ViewerSession session;
            QSignalSpy trashed(&session, &ViewerSession::trashed);
            {
                const FoldersWait wait;
                session.openPath(album.filePath("b.jpg"));
                QTRY_VERIFY(!session.busy() && !session.imageSource().isEmpty());
                session.trash();
                QCOMPARE(session.count(), 0);
                QCOMPARE(session.errorAction(), "Undo");
            }
            QTRY_VERIFY(!session.folderReading());
            QVERIFY(!session.folderPending());
            QCOMPARE(session.count(), alone ? 0 : 1);
            // The filmstrip says it when there is one.
            QCOMPARE(trashed.size(), alone ? 0 : 1);
            QCOMPARE(session.errorAction(), alone ? "Undo" : "");
            session.undoTrash();
            QCOMPARE(session.fileName(), "b.jpg");
            QTRY_VERIFY(!session.folderReading());
            QCOMPARE(session.count(), alone ? 1 : 2);
            QVERIFY(!session.folderPending() && session.error().isEmpty());
        }
    }

    void trashWhileAnAlbumIsReadAgain()
    {
        QTemporaryDir album;
        for (auto name : {"a.jpg", "b.jpg", "c.jpg"})
            QVERIFY(QFile::copy(QStringLiteral(SAMPLE_DIR "/IMG_2845.jpg"), album.filePath(name)));
        ViewerSession session;
        const auto shown = [&] { return !session.busy() && !session.imageSource().isEmpty(); };
        session.openPath(album.filePath("b.jpg"));
        QTRY_COMPARE(session.count(), 3);
        session.toggleFavorite();

        // A file that came meanwhile still shows.
        QVERIFY(QFile::copy(album.filePath("a.jpg"), album.filePath("d.jpg")));
        {
            const FoldersWait wait;
            session.openPath(album.filePath("a.jpg"));
            QTRY_VERIFY(shown());
            session.trash();
            QCOMPARE(session.count(), 2);
        }
        QTRY_VERIFY(!session.folderReading());
        QCOMPARE(session.count(), 3);

        session.select(1);
        QCOMPARE(session.fileName(), "c.jpg");
        QTRY_VERIFY(shown());
        {
            const FoldersWait wait;
            session.toggleFavorites();
            session.trash();
        }
        QTRY_VERIFY(!session.folderReading());
        QVERIFY(session.favoritesOnly());
        QCOMPARE(session.count(), 1);
        QCOMPARE(session.fileName(), "b.jpg");

        // No favorites are left, and nothing else could say where the photo went.
        session.toggleFavorites();
        QTRY_COMPARE(session.count(), 2);
        QCOMPARE(session.fileName(), "b.jpg");
        QTRY_VERIFY(shown());
        {
            const FoldersWait wait;
            session.toggleFavorites();
            session.trash();
            QCOMPARE(session.count(), 1);
        }
        QTRY_VERIFY(!session.folderReading());
        QCOMPARE(session.count(), 0);
        QCOMPARE(session.error(), "Moved to Trash");
        QCOMPARE(session.errorAction(), "Undo");
        session.resolveError();
        QCOMPARE(session.fileName(), "b.jpg");
        QVERIFY(session.favorite());
        session.toggleFavorite();
    }

    void declinedFolderKeepsThePhoto()
    {
        QTemporaryDir locked;
        for (auto name : {"a.jpg", "b.jpg"})
            QVERIFY(QFile::copy(QStringLiteral(SAMPLE_DIR "/IMG_2845.jpg"), locked.filePath(name)));
        const auto all = QFile::permissions(locked.path());
        // Known files stay reachable, but the folder can't be listed.
        QVERIFY(QFile::setPermissions(locked.path(), QFile::ExeOwner));
        const auto unlock = qScopeGuard([&] { QFile::setPermissions(locked.path(), all); });
        ViewerSession session;
        session.openPath(locked.filePath("b.jpg"));
        QVERIFY(session.folderPending());
        QTRY_VERIFY(!session.folderPending());
        QVERIFY(!session.folderAccessAsked());
        QTRY_VERIFY(!session.imageSource().isEmpty());
        QCOMPARE(session.count(), 1);
        QVERIFY(session.error().isEmpty());

        for (int i = 0; i < 2; ++i) {
            session.toggleFavorites();
            QTRY_VERIFY(!session.folderReading());
            QCOMPARE(session.fileName(), "b.jpg");
            QVERIFY(session.error().isEmpty() && !session.favoritesOnly());
        }
        ViewerSession recent;
        recent.openRecentFolder(locked.path());
        QTRY_COMPARE(recent.error(), "Couldn’t open that folder");

        // Allowed in System Settings meanwhile.
        QVERIFY(QFile::setPermissions(locked.path(), all));
        session.openPath(locked.filePath("b.jpg"));
        QTRY_COMPARE(session.count(), 2);
        QCOMPARE(session.fileName(), "b.jpg");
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

    void loopMigratesRepeat()
    {
        QSettings().setValue("repeat", true);
        ViewerSession session;
        QVERIFY(session.loop());
        session.setLoop(false);
        QVERIFY(!QSettings().contains("repeat"));
        QVERIFY(!ViewerSession().loop());
    }

    void loopWrapsStepping()
    {
        ViewerSession session;
        session.setLoop(false);
        session.openPath(path("img10.jpg"));
        QTRY_COMPARE(session.index(), 2);
        session.step(1);
        QCOMPARE(session.index(), 2);
        session.setLoop(true);
        session.step(1);
        QCOMPARE(session.index(), 0);
        session.step(-1);
        QCOMPARE(session.index(), 2);
        session.setLoop(false);
    }

    void slideshowStopsWithoutLoop()
    {
        ViewerSession session;
        session.setInterval(1);
        session.setLoop(false);
        session.openPath(path("img10.jpg"));
        QTRY_COMPARE(session.index(), 2);
        QTRY_VERIFY(!session.busy());
        session.togglePlay();
        QTRY_VERIFY_WITH_TIMEOUT(!session.playing(), 2000);
        QCOMPARE(session.index(), 2);
        session.setLoop(true);
        session.togglePlay();
        QTRY_COMPARE_WITH_TIMEOUT(session.index(), 0, 2000);
        session.togglePlay();
        session.setLoop(false);
        session.setInterval(4);
    }

    void restoreLastFolder()
    {
        QTemporaryDir recent;
        const auto photo = recent.filePath("last.jpg");
        QVERIFY(QFile::copy(path("img1.jpg"), photo));
        ViewerSession opened;
        opened.openPath(photo);
        ViewerSession disabled;
        disabled.restoreLastFolder();
        QVERIFY(disabled.path().isEmpty());
        opened.setReopenLastFolder(true);
        ViewerSession restored;
        restored.restoreLastFolder();
        QTRY_COMPARE(restored.path(), photo);

        QVERIFY(QFile::remove(photo));
        ViewerSession empty;
        empty.restoreLastFolder();
        QTest::qWait(100);
        QVERIFY(empty.path().isEmpty());
        QVERIFY(empty.error().isEmpty());
        QVERIFY(recent.remove());
        ViewerSession missing;
        missing.restoreLastFolder();
        QVERIFY(missing.path().isEmpty());
        QVERIFY(missing.error().isEmpty());
        opened.setReopenLastFolder(false);
    }

    void preferenceBounds()
    {
        ViewerSession session;
        session.setDim(150);
        QCOMPARE(session.dim(), 100);
        QCOMPARE(ViewerSession().dim(), 100);
        session.setDim(-5);
        QCOMPARE(session.dim(), 0);
        QCOMPARE(ViewerSession().dim(), 0);
        session.setHideControlsAfter(4);
        QCOMPARE(session.hideControlsAfter(), 2);
        QCOMPARE(ViewerSession().hideControlsAfter(), 2);
        session.setHideControlsAfter(5);
        QCOMPARE(session.hideControlsAfter(), 5);
        QCOMPARE(ViewerSession().hideControlsAfter(), 5);
        QVERIFY(session.maps());
        session.setMaps(false);
        QVERIFY(!ViewerSession().maps());
        session.setMaps(true);
    }

    void copyPhoto()
    {
        ViewerSession session;
        session.openPath(path("img1.jpg"));
        QTRY_VERIFY(!session.imageSource().isEmpty());
        session.rotate(90);
        session.copyPhoto();
        auto *clipboard = QGuiApplication::clipboard();
        const auto *mime = clipboard->mimeData();
        QVERIFY(mime->hasImage());
        QCOMPARE(qvariant_cast<QImage>(mime->imageData()).size(), QSize(1333, 2000));
        QCOMPARE(mime->urls().value(0).toLocalFile(), session.path());
        session.copyPath();
        QCOMPARE(clipboard->text(), session.path());

        // A photo larger than the screen is copied in full, also after moving on.
        QTemporaryDir folder;
        QImage large(9000, 1000, QImage::Format_RGB32);
        large.fill(Qt::darkGreen);
        QVERIFY(large.save(folder.filePath("a.jpg")) && large.save(folder.filePath("b.jpg")));
        const auto copied = [&] { return qvariant_cast<QImage>(clipboard->mimeData()->imageData()).size(); };
        session.openPath(folder.filePath("a.jpg"));
        QTRY_COMPARE(session.count(), 2);
        QTRY_VERIFY(!session.busy() && !session.imageSource().isEmpty());
        session.rotate(90);
        session.copyPhoto();
        QVERIFY(copied().height() < 9000);
        session.step(1);
        QTRY_COMPARE(copied(), QSize(1000, 9000));
        QCOMPARE(clipboard->mimeData()->urls().value(0).toLocalFile(), folder.filePath("a.jpg"));

        // It never replaces a later copy.
        QTRY_VERIFY(!session.busy() && !session.imageSource().isEmpty());
        session.copyPhoto();
        session.copyPath();
        QTest::qWait(1000);
        QCOMPARE(clipboard->text(), session.path());
        clipboard->clear();
    }

    void copyShownAnimationFrame()
    {
        // Two 4000 x 4 frames, wider than the screen: red for 50 ms, then blue for 10 s.
        const auto bytes = QByteArray::fromBase64(
            "R0lGODlhoA8EAPAAAP8AAAAAACH/C05FVFNDQVBFMi4wAwEAAAAh+QQABQAAACwAAAAAoA8EAAACmYSPqcvt"
            "D6OctNqLs968+w+G4kiW5omm6sq27gvH8kzX9o3n+s73/g8MCofEovGITCqXzKbzCY1Kp9Sq9YrNarfcrvcL"
            "DovH5LL5jE6r1+y2+w2Py+f0uv2Oz+v3/L7/DxgoOEhYaHiImKi4yNjo+AgZKTlJWWl5iZmpucnZ6fkJGio6"
            "SlpqeoqaqrrK2ur6ChsrO0tba5tUAAAh+QQA6AMAACwAAAAAoA8EAIAAAP8AAAACmYSPqcvtD6OctNqLs968"
            "+w+G4kiW5omm6sq27gvH8kzX9o3n+s73/g8MCofEovGITCqXzKbzCY1Kp9Sq9YrNarfcrvcLDovH5LL5jE6r"
            "1+y2+w2Py+f0uv2Oz+v3/L7/DxgoOEhYaHiImKi4yNjo+AgZKTlJWWl5iZmpucnZ6fkJGio6SlpqeoqaqrrK"
            "2ur6ChsrO0tba5tUAAA7");
        QTemporaryDir dir;
        QFile file(dir.filePath("moving.gif"));
        QVERIFY(file.open(QFile::WriteOnly));
        QCOMPARE(file.write(bytes), bytes.size());
        file.close();
        ViewerSession session;
        std::unique_ptr<QQuickImageProvider> provider(session.imageProvider());
        session.openPath(file.fileName());
        QTRY_VERIFY(!session.imageSource().isEmpty());
        QTRY_COMPARE(provider->requestImage("current/test", nullptr, {}).pixelColor(0, 0),
                     QColor(Qt::blue));
        session.copyPhoto();
        QThreadPool::globalInstance()->waitForDone();
        QCoreApplication::processEvents();
        const auto copied = qvariant_cast<QImage>(QGuiApplication::clipboard()->mimeData()->imageData());
        QCOMPARE(copied.size(), QSize(4000, 4));
        QCOMPARE(copied.pixelColor(0, 0), QColor(Qt::blue));
        QGuiApplication::clipboard()->clear();
    }

    void adaptivePreloading()
    {
        constexpr int budget = 128 * 1024;
        QCOMPARE(preloadRows(5, 11, 0, budget), QList<int>({6, 4, 7, 3}));
        QCOMPARE(preloadRows(5, 11, 1, budget), QList<int>({6, 4, 7, 3, 8, 9, 10}));
        QCOMPARE(preloadRows(5, 11, -1, budget), QList<int>({4, 6, 3, 7, 2, 1, 0}));
        QCOMPARE(preloadRows(0, 11, -1, budget), QList<int>({1, 2}));
        QCOMPARE(preloadRows(10, 11, 1, budget), QList<int>({9, 8}));
        QCOMPARE(preloadRows(5, 11, -1, 32 * 1024), QList<int>({4}));
        QVERIFY(preloadRows(5, 11, 1, 16 * 1024).isEmpty());
        QVERIFY(preloadRows(-1, 0, 0, budget).isEmpty());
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

    void tourEndsWithAPhoto()
    {
        ViewerSession session;
        QVERIFY(!session.touring());
        session.setTouring(true);
        bool pathSet = false;
        connect(&session, &ViewerSession::touringChanged, &session,
                [&] { pathSet = !session.path().isEmpty(); });

        // Neither opens anything, so the start screen and its tour stay.
        session.openPath(path("notes.txt"));
        QVERIFY(session.touring());
        QTemporaryDir empty;
        session.openPath(empty.path());
        QTRY_VERIFY(!session.folderReading());
        QVERIFY(session.touring());

        // A missing photo has its own error screen, so it ends the tour too.
        for (const auto &file : {QStringLiteral(SAMPLE_DIR "/IMG_2846.jpg"), path("missing.jpg")}) {
            session.openPath(empty.path());
            session.setTouring(true);
            pathSet = false;
            session.openPath(file);
            QVERIFY(!session.touring());
            QVERIFY(pathSet);
        }

        // A folder has no photo until its scan answers, so the tour lasts until then.
        session.openPath(empty.path());
        session.setTouring(true);
        pathSet = false;
        session.openPath(folder.path());
        QVERIFY(session.touring());
        QTRY_VERIFY(!session.touring());
        QVERIFY(pathSet);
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

    void emptiedFolderClosesThePhoto()
    {
        QTemporaryDir dir;
        for (auto name : {"a.jpg", "b.jpg"})
            QVERIFY(QFile::copy(path("img1.jpg"), dir.filePath(name)));
        ViewerSession s;
        s.openPath(dir.filePath("a.jpg"));
        QTRY_COMPARE(s.count(), 2);
        QVERIFY(QFile::remove(dir.filePath("a.jpg")) && QFile::remove(dir.filePath("b.jpg")));
        QSignalSpy changed(&s, &ViewerSession::pathChanged);
        s.setSortMode(1);
        QTRY_COMPARE(s.count(), 0);
        QVERIFY(!changed.isEmpty());
        QVERIFY(s.path().isEmpty());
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

    void rawPreviewThenDevelopment()
    {
        // Synthetic 64 x 64 Bayer DNG with a distinct, solid red 48 x 32 JPEG preview.
        const auto bytes = qUncompress(QByteArray::fromBase64(
            "AAAkWnja7ZpLTsMwFEWv45DaSdrY6YcJSIVOEKOKDQBCqihDECCxmqpz2AELgFUwQFkDnwkrIdj5gNvC"
            "oFRCDN6NnFw5773jZHzH410IAD28wwdDJVb6A2sd7zFeeGUWr7xdQeUHEyBhnpkEXJwdQ1X+9PASupoD"
            "D0id3q7jew5rva7vAxtOzfWU2xFmebiZsmK+OaSXZqU3bWjX3jR0sq8zbGblzDwHtrIQ0viJ2bjKyvld"
            "O2sbf6j6q/DDc5n3v9L5itf9ihfxiU984hOf+MQnPvGJT3ziE5/4xCc+8YlPfOITn/jEJz7xiU984hOf"
            "+MRfmR9/5j6Yk/sYOrmPvpP7EE7uo+HkPgKz6nzHzuD7fAd38h19J9+xx2bzHf9T+VP+BnUyGo+KUAmz"
            "R81fcQTuWdk7N/ID30oEwVogRRhKIWUYJ3EYtSIpm7rZSpTSKozTdqraxis7hNlO7gvTqCIZqaWVP0AL"
            "81eHnGl4mnHN8kd0i6POSJjtjlr4zWa3x9h8dUPaar1Y/YKYM8PhGvu4VdndZL4kyZ8/AFMNLO0="));
        QTemporaryDir dir;
        QFile file(dir.filePath("preview.DNG"));
        QVERIFY(file.open(QFile::WriteOnly));
        QCOMPARE(file.write(bytes), bytes.size());
        file.close();

        const auto thumbnail = Imaging::rawPreview(file.fileName(), {24, 24});
        QCOMPARE(thumbnail.size(), QSize(24, 16));
        QVERIFY(thumbnail.colorSpace().isValid());
        QVERIFY(qRed(thumbnail.convertedToColorSpace(QColorSpace::SRgb).pixel(0, 0)) > 240);

        QVERIFY(QFile::copy(file.fileName(), dir.filePath("second.dng")));
        QVERIFY(QFile::copy(file.fileName(), dir.filePath("third.dng")));
        ViewerSession session;
        std::unique_ptr<QQuickImageProvider> provider(session.imageProvider());
        QList<QSize> frames;
        connect(&session, &ViewerSession::frameChanged, this, [&] {
            if (session.imageSource().isEmpty())
                return;
            frames << provider->requestImage("current/test", nullptr, {}).size();
            QCOMPARE(session.imageSize(), QSize(64, 64));
            QCOMPARE(session.busy(), frames.size() == 1);
        });
        session.openPath(file.fileName());
        QTRY_VERIFY(!session.busy());
        QVERIFY2(session.error().isEmpty(), qPrintable(session.error()));
        QCOMPARE(frames, QList<QSize>({{48, 32}, {64, 64}}));
        QTRY_COMPARE(session.count(), 3);
        frames.clear();
        session.step(1);
        QCOMPARE(session.fileName(), "second.dng");
        QTRY_VERIFY(!session.imageSource().isEmpty());
        QVERIFY(session.busy());
        QCOMPARE(frames, QList<QSize>({{48, 32}}));
        frames.clear();
        session.step(1);
        QCOMPARE(session.fileName(), "third.dng");
        QTRY_VERIFY(!session.busy());
        QVERIFY2(session.error().isEmpty(), qPrintable(session.error()));
        QCOMPARE(frames, QList<QSize>({{48, 32}, {64, 64}}));
        frames.clear();
        session.step(-1);
        // The skipped preview is still available synchronously on reversal.
        QCOMPARE(frames, QList<QSize>({{48, 32}}));
        session.zoomed(true);
        QTRY_VERIFY(!session.busy());
        QCOMPARE(frames, QList<QSize>({{48, 32}, {64, 64}}));
        QTRY_VERIFY(session.details().contains("second.dng"));
        QVERIFY(file.open(QFile::ReadOnly));
        QCOMPARE(file.readAll(), bytes);
    }

    void placeComesWithTheDetails()
    {
        QTemporaryDir dir;
        const auto write = [&](const QString &name, const QByteArray &bytes) {
            QFile file(dir.filePath(name));
            return file.open(QFile::WriteOnly) && file.write(bytes) == bytes.size();
        };
        QVERIFY(write("1.jpg", exifJpeg({{57, 1}, {0, 1}, {0, 1}}, "N", {{6, 1}, {0, 1}, {0, 1}}, "W",
                                          "SONY", "ILCE-7M4")));
        QVERIFY(write("2.jpg", plainJpeg({4, 4}, Qt::red)));
        ViewerSession session;
        QList<std::pair<QString, QPointF>> changes;
        connect(&session, &ViewerSession::detailsChanged, this, [&] {
            changes.append({session.details().section('\n', 0, 0), session.place()});
        });
        session.openPath(dir.filePath("1.jpg"));
        QTRY_COMPARE(changes.size(), 1);
        QCOMPARE(session.property("place").toPointF(), QPointF(-6, 57));
        QCOMPARE(session.property("region").toString(), "Highland, Scotland");
        // The camera's drawing is there when the details are.
        auto camera = session.property("camera").toMap();
        QCOMPARE(camera.value("maker").toString(), "Sony");
        QCOMPARE(camera.value("name").toString(), "A7 IV");
        QCOMPARE(camera.value("lines").toStringList().size(), 3);
        QVERIFY(!camera.value("bounds").toRectF().isEmpty());
        QTRY_COMPARE(session.count(), 2);
        session.step(1);
        QTRY_COMPARE(changes.size(), 2);
        QCOMPARE(changes, (QList<std::pair<QString, QPointF>>{{"1.jpg", {-6, 57}}, {"2.jpg", {}}}));
        // No place is not a place at zero and zero, in the Atlantic.
        QCOMPARE(session.property("region"), QVariant(QString()));
        camera = session.property("camera").toMap();
        // No camera is named, so the generic one is drawn.
        QVERIFY(camera.value("name").toString().isEmpty());
        QCOMPARE(camera.value("lines").toStringList().value(0), Imaging::cameraArt("generic").lines[0]);
    }

    void zoomedRawThatCannotBeDeveloped_data()
    {
        QTest::addColumn<bool>("early");
        QTest::newRow("loaded") << false;
        QTest::newRow("loading") << true;
    }

    void zoomedRawThatCannotBeDeveloped()
    {
        QFETCH(bool, early);
        // The JPEG inside is whole, but the sensor data starts just before the end of the file.
        auto bytes = dngWith({{plainJpeg({64, 64}, Qt::red), {64, 64}}});
        const int entries = qFromLittleEndian<quint16>(bytes.constData() + 8);
        for (int i = 0; i < entries; ++i) {
            if (qFromLittleEndian<quint16>(bytes.constData() + 10 + 12 * i) == 273)
                qToLittleEndian(quint32(bytes.size() - 100), bytes.data() + 18 + 12 * i);
        }
        QTemporaryDir dir;
        QFile file(dir.filePath("cut.dng"));
        QVERIFY(file.open(QFile::WriteOnly));
        QCOMPARE(file.write(bytes), bytes.size());
        file.close();
        ViewerSession session;
        std::unique_ptr<QQuickImageProvider> provider(session.imageProvider());
        session.openPath(file.fileName());
        if (!early)
            QTRY_VERIFY(!session.busy() && !session.imageSource().isEmpty());
        session.zoomed(true);
        QTRY_VERIFY(!session.busy() && !session.error().isEmpty());
        QVERIFY(!session.imageSource().isEmpty());
        const auto color = provider->requestImage("current/test", nullptr, {})
                               .convertedToColorSpace(QColorSpace::SRgb).pixelColor(32, 32);
        QVERIFY(color.red() > 240 && color.green() < 20);
    }

    void zoomedBrokenPhotoWhileLoading()
    {
        QTemporaryDir dir;
        QFile file(dir.filePath("broken.dng"));
        QVERIFY(file.open(QFile::WriteOnly));
        QVERIFY(file.write("broken") > 0);
        file.close();
        ViewerSession session;
        QSignalSpy failed(&session, &ViewerSession::failed);
        session.openPath(file.fileName());
        session.zoomed(true);
        QTRY_VERIFY(!session.busy() && !session.error().isEmpty());
        QVERIFY(session.imageSource().isEmpty());
        // It gives up after one more try.
        const auto failures = failed.size();
        QTest::qWait(500);
        QCOMPARE(failed.size(), failures);
        QVERIFY(!session.busy());
    }

    void fullSizeJpegInsideRaw()
    {
        // The JPEG inside has as many pixels as the RAW, which is still developed to zoom or copy.
        QTemporaryDir dir;
        QFile file(dir.filePath("photo.dng"));
        QVERIFY(file.open(QFile::WriteOnly));
        QVERIFY(file.write(dngWith({{plainJpeg({64, 64}, Qt::red), {64, 64}}})) > 0);
        file.close();
        const auto isRed = [](const QImage &image) {
            const auto color = image.convertedToColorSpace(QColorSpace::SRgb).pixelColor(32, 32);
            return color.red() > 240 && color.green() < 20;
        };
        ViewerSession session;
        std::unique_ptr<QQuickImageProvider> provider(session.imageProvider());
        const auto shown = [&] { return provider->requestImage("current/test", nullptr, {}); };
        const auto copied = [] {
            return qvariant_cast<QImage>(QGuiApplication::clipboard()->mimeData()->imageData());
        };
        session.openPath(file.fileName());
        QTRY_VERIFY(!session.busy() && !session.imageSource().isEmpty());
        QVERIFY(isRed(shown()));
        session.copyPhoto();
        QTRY_VERIFY(!isRed(copied()));
        QCOMPARE(copied().size(), QSize(64, 64));
        session.zoomed(true);
        QTRY_VERIFY(!isRed(shown()));
        QCOMPARE(shown().size(), QSize(64, 64));
    }

#ifdef Q_OS_MACOS
    void copyDevelopedRaw()
    {
        // Apple's full picture is two rows shorter than the size LibRaw reports.
        QTemporaryDir dir;
        QFile file(dir.filePath("photo.dng"));
        QVERIFY(file.open(QFile::WriteOnly));
        QVERIFY(file.write(grayDng({512, 512}, 1, {512, 510})) > 0);
        file.close();
        ViewerSession session;
        std::unique_ptr<QQuickImageProvider> provider(session.imageProvider());
        session.openPath(file.fileName());
        QTRY_VERIFY(!session.busy() && !session.imageSource().isEmpty());
        session.zoomed(true);
        QTRY_VERIFY(!session.busy());
        QCOMPARE(session.imageSize(), QSize(512, 512));
        if (!qEnvironmentVariableIsSet("SHOTVIEW_PROCESSOR"))
            QCOMPARE(provider->requestImage("current/test", nullptr, {}).size(), QSize(512, 510));
        QSignalSpy changed(QGuiApplication::clipboard(), &QClipboard::dataChanged);
        session.copyPhoto();
        QThreadPool::globalInstance()->waitForDone();
        QCoreApplication::processEvents();
        QCOMPARE(changed.size(), 1); // It isn't developed again.
    }

    void brightPhotoFollowsDisplay()
    {
        if (QOperatingSystemVersion::current() < QOperatingSystemVersion(QOperatingSystemVersion::MacOS, 15))
            QSKIP("HDR photos need macOS 15");
        if (qEnvironmentVariableIsSet("SHOTVIEW_PROCESSOR"))
            QSKIP("HDR photos need the graphics chip");
        ViewerSession session;
        session.openPath(BRIGHT_PHOTO);
        QTRY_VERIFY(!session.busy());
        QVERIFY(!session.showsHdr());
        session.setDisplayHdr(true);
        QTRY_VERIFY(session.showsHdr());
        QTRY_VERIFY(!session.busy());
        // Other apps get the normal photo.
        session.copyPhoto();
        QTRY_VERIFY(!Imaging::isHdr(QGuiApplication::clipboard()->image()));
        session.setDisplayHdr(false);
        QTRY_VERIFY(!session.imageSource().isEmpty() && !session.showsHdr());
    }
#endif

    void softColors()
    {
        QImage photo(320, 200, QImage::Format_RGB32);
        photo.fill(Qt::red);
        for (int y = 0; y < photo.height(); ++y)
            for (int x = photo.width() / 2; x < photo.width(); ++x)
                photo.setPixelColor(x, y, Qt::blue);
        const auto soft = softImage(photo);
        QCOMPARE(soft.size(), QSize(144, 98));
        const auto left = soft.pixelColor(0, 49), right = soft.pixelColor(143, 49);
        QVERIFY(left.red() > 200 && left.blue() < 30);
        QVERIFY(right.blue() > 200 && right.red() < 30);
        int most = 0;
        const auto step = [&](int x, int y, int toX, int toY) {
            const auto a = soft.pixelColor(x, y), b = soft.pixelColor(toX, toY);
            most = std::max({most, qAbs(a.red() - b.red()), qAbs(a.green() - b.green()), qAbs(a.blue() - b.blue())});
        };
        for (int y = 0; y < soft.height(); ++y) {
            for (int x = 0; x < soft.width(); ++x) {
                step(x, y, std::min(x + 1, soft.width() - 1), y);
                step(x, y, x, std::min(y + 1, soft.height() - 1));
            }
        }
        QVERIFY2(most <= 12, qPrintable(QString::number(most)));
        QVERIFY(softImage({}).isNull());
    }

    // White text stays readable on the soft colors under the lighter side of their dark layer.
    void softColorsKeepTextReadable()
    {
        const auto contrast = [](const QImage &photo) {
            const auto soft = softImage(photo);
            double lowest = 21;
            for (int y = 0; y < soft.height(); ++y) {
                for (int x = 0; x < soft.width(); ++x) {
                    const auto pixel = soft.pixelColor(x, y);
                    // Half of #090a0d over it.
                    const auto linear = [](int value, int dark) {
                        const double c = (value + dark) / 2. / 255;
                        return c <= .04045 ? c / 12.92 : std::pow((c + .055) / 1.055, 2.4);
                    };
                    const double light = .2126 * linear(pixel.red(), 9) + .7152 * linear(pixel.green(), 10)
                        + .0722 * linear(pixel.blue(), 13);
                    lowest = std::min(lowest, 1.05 / (light + .05));
                }
            }
            return lowest;
        };
        const QDir samples(SAMPLE_DIR);
        double lowest = 21;
        for (const auto &name : samples.entryList({"*.jpg"}))
            lowest = std::min(lowest, contrast(QImage(samples.filePath(name))));
        QVERIFY2(lowest >= 4.5 && lowest < 21, qPrintable(QString::number(lowest)));
        QImage white(320, 200, QImage::Format_RGB32);
        white.fill(Qt::white);
        QVERIFY2(contrast(white) >= 4.5, qPrintable(QString::number(contrast(white))));
    }

    // The provider makes them from the thumbnail. A file that can't be read gives one clear pixel.
    void softThumbnail()
    {
        ViewerSession session;
        std::unique_ptr<QQuickAsyncImageProvider> provider(session.thumbnailProvider());
        const auto soft = [&](const QString &file) {
            const auto key = ("1/0/" + file).toUtf8().toBase64(QByteArray::Base64UrlEncoding);
            std::unique_ptr<QQuickImageResponse> response(
                provider->requestImageResponse("soft/profile/" + QString::fromLatin1(key), {}));
            QSignalSpy done(response.get(), &QQuickImageResponse::finished);
            if (done.isEmpty() && !done.wait())
                return QImage();
            std::unique_ptr<QQuickTextureFactory> texture(response->textureFactory());
            return texture->image();
        };
        QCOMPARE(soft(path("img1.jpg")).size(), QSize(144, 98));
        const auto none = soft(path("missing.jpg"));
        QCOMPARE(none.size(), QSize(1, 1));
        QCOMPARE(qAlpha(none.pixel(0, 0)), 0);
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

    void stackRawBehindItsPhoto()
    {
        QTemporaryDir dir;
        // Only the JPEG takes the RAW when a camera saved an HEIC too.
        for (const auto name : {"both.jpg", "both.hif", "both.crw", "heic.HEIC", "heic.CR3", "hif.hif",
                                "hif.nef", "heif.heif", "heif.arw", "alone.dng", "alone.png", "plain.heic"}) {
            QFile file(dir.filePath(name));
            QVERIFY(file.open(QFile::WriteOnly));
        }
        QStringList stacked;
        for (const auto &photo : scanFolder(dir.path(), 0, true, false, {}))
            stacked += QFileInfo(photo.path).fileName() + ' ' + QFileInfo(photo.alternate).fileName() + ' ' + photo.pair();
        QCOMPARE(stacked, (QStringList{"alone.dng  ", "alone.png  ", "both.hif  ", "both.jpg both.crw JPEG",
                                       "heic.HEIC heic.CR3 HEIC", "heif.heif heif.arw HEIC", "hif.hif hif.nef HEIC",
                                       "plain.heic  "}));
        QCOMPARE(scanFolder(dir.path(), 0, false, false, {}).size(), 12);
    }

    void groupedTarget()
    {
        QVERIFY(QFile::copy(path("img2.jpg"),path("img2.cr2")));
        ViewerSession s;
        s.setGroupRaw(true);
        s.openPath(path("img2.jpg"));
        QTRY_COMPARE(s.pair(), "JPEG");
        QCOMPARE(s.count(), 3);
        s.switchPair();
        QCOMPARE(s.fileName(), "img2.cr2");
        QCOMPARE(s.pair(), "JPEG");
        s.switchPair();
        QCOMPARE(s.fileName(), "img2.jpg");
        s.setGroupRaw(false);
        QTRY_COMPARE(s.count(), 4);
    }

    void stackChoiceStays()
    {
        QTemporaryDir dir;
        const auto raw = dngWith({{plainJpeg({64, 64}, Qt::red), {64, 64}}});
        for (const auto name : {"a.jpg", "b.jpg", "c.jpg"})
            QVERIFY(QFile::copy(path("img2.jpg"), dir.filePath(name)));
        for (const auto name : {"a.dng", "b.dng"}) {
            QFile file(dir.filePath(name));
            QVERIFY(file.open(QFile::WriteOnly) && file.write(raw) == raw.size());
        }
        const auto restore = qScopeGuard([] { QSettings().clear(); });
        {
            ViewerSession s;
            std::unique_ptr<QQuickImageProvider> provider(s.imageProvider());
            const auto red = [&] {
                const auto color = provider->requestImage("current/test", nullptr, {})
                                       .convertedToColorSpace(QColorSpace::SRgb).pixelColor(32, 32);
                return color.red() > 240 && color.green() < 20;
            };
            s.setGroupRaw(true);
            s.openPath(dir.filePath("a.jpg"));
            QTRY_COMPARE(s.count(), 3);
            QVERIFY(!s.rawFront());
            const auto picture = s.thumbnail();
            s.switchPair();
            QCOMPARE(s.fileName(), "a.dng");
            QVERIFY(s.rawFront() && s.rawFirst());
            QCOMPARE(s.thumbnail(), picture); // Nothing loads again in the filmstrip.
            QTRY_VERIFY(!s.busy());
            QVERIFY(!red()); // Developed, not the JPEG inside.
            s.step(1);
            QCOMPARE(s.fileName(), "b.dng");
            s.step(1);
            QCOMPARE(s.fileName(), "c.jpg");
            QVERIFY(!s.rawFront() && s.rawFirst());
        }
        ViewerSession s;
        std::unique_ptr<QQuickImageProvider> provider(s.imageProvider());
        // The file that was opened shows, whatever the choice.
        s.openPath(dir.filePath("b.jpg"));
        QTRY_COMPARE(s.count(), 3);
        QCOMPARE(s.fileName(), "b.jpg");
        s.step(-1);
        QCOMPARE(s.fileName(), "a.dng");
        s.switchPair();
        QCOMPARE(s.fileName(), "a.jpg");
        QVERIFY(!s.rawFirst());
        // A RAW opened by itself is developed too, once its JPEG is known.
        s.openPath(dir.filePath("b.dng"));
        QCOMPARE(s.fileName(), "b.dng");
        QTRY_COMPARE(s.pair(), "JPEG");
        QTRY_VERIFY(!s.busy());
        QTRY_VERIFY(provider->requestImage("current/test", nullptr, {})
                        .convertedToColorSpace(QColorSpace::SRgb).pixelColor(32, 32).green() > 20);
        // A RAW that is gone meanwhile leaves its JPEG in front.
        QVERIFY(QFile::remove(dir.filePath("a.dng")));
        s.switchPair();
        s.switchPair();
        QVERIFY(s.rawFirst());
        s.select(0);
        QCOMPARE(s.fileName(), "a.jpg");
    }
};
QTEST_MAIN(SessionTest)
#include "tst_session.moc"
