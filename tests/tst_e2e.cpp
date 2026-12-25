#include "viewerfixture.h"
#include "core/viewport.h"
#include "platform/desktop.h"
#ifdef Q_OS_MACOS
#include "platform/macos/defaultviewer.h"
#endif

#include <QBuffer>
#include <QDate>
#include <QImageReader>
#include <QQuickItem>
#include <QSaveFile>
#include <QScopeGuard>
#include <QScreen>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QUuid>

namespace {
#ifdef Q_OS_MACOS
class FakeDefaultViewer final : public DefaultViewer
{
public:
    using DefaultViewer::DefaultViewer;
    using DefaultViewer::finished;
    using DefaultViewer::Formats;
    std::optional<Formats> remaining = Formats{{"JPEG", "public.jpeg"}, {"PNG", "public.png"}};
    QStringList requests;

    std::optional<Formats> availableFormats() const override { return remaining; }
    void request(const QString &identifier) override { requests.append(identifier); }
};
#endif

QByteArray jpeg(Qt::GlobalColor color)
{
    QImage image(96, 48, QImage::Format_RGB32);
    image.fill(color);
    QBuffer buffer;
    if (!buffer.open(QIODevice::WriteOnly) || !image.save(&buffer, "JPEG"))
        return {};
    return buffer.data();
}

bool replaceFile(const QString &path, const QByteArray &data)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() || !file.commit())
        return false;
    QFile output(path);
    return output.open(QIODevice::ReadWrite)
        && output.setFileTime(QDateTime::fromSecsSinceEpoch(1717000000), QFileDevice::FileModificationTime);
}

QByteArray contents(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}
}

class EndToEndTest : public QObject
{
    Q_OBJECT
    QTemporaryDir dir;
    std::unique_ptr<ViewerSession> session;
    std::unique_ptr<QQmlApplicationEngine> engine;
    QQuickWindow *window = nullptr;
    std::unique_ptr<Desktop> desktop;
    QByteArray first = jpeg(Qt::red);
    QByteArray second = jpeg(Qt::blue);

    static QQuickItem *visualItem(QQuickItem *parent, const QString &name)
    {
        for (auto *child : parent->childItems()) {
            if (child->objectName() == name && child->isVisible())
                return child;
            if (auto *match = visualItem(child, name))
                return match;
        }
        return nullptr;
    }

    void click(const char *name)
    {
        auto *item = window->findChild<QQuickItem *>(name);
        if (!item)
            item = visualItem(window->contentItem(), QString::fromUtf8(name));
        QVERIFY2(item, name);
        QTRY_VERIFY(item->isVisible() && item->isEnabled());
        QTest::mouseClick(item->window(), Qt::LeftButton, {},
                          item->mapToScene(item->boundingRect().center()).toPoint());
    }

    void open(const QString &path)
    {
        session->openUrl(QUrl::fromLocalFile(path));
        QTRY_VERIFY(!session->busy() && !session->imageSource().isEmpty());
        QTRY_VERIFY(window->findChild<QQuickItem *>("mainPhoto")->isVisible());
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        qmlRegisterType<Viewport>("ShotView", 1, 0, "Viewport");
        QVERIFY(dir.isValid());
        QVERIFY(!first.isEmpty() && !second.isEmpty() && first != second);
        // Pad with JPEG comments so the two different images have identical lengths.
        const auto length = qMax(first.size(), second.size()) + 4;
        for (auto *bytes : {&first, &second}) {
            const auto size = length - bytes->size();
            QVERIFY(size < 256);
            QByteArray comment(size, ' ');
            comment.replace(0, 3, QByteArray::fromHex("fffe00"));
            comment[3] = char(size - 2);
            bytes->insert(2, comment);
        }
    }

    void init()
    {
        QSettings().clear();
        session = std::make_unique<ViewerSession>();
        engine = std::make_unique<QQmlApplicationEngine>();
        window = loadViewer(*engine, *session);
        QVERIFY(window);
        desktop = std::make_unique<Desktop>(*window);
        desktop->show();
        QTRY_VERIFY(window->isExposed());
    }

    void cleanup()
    {
        desktop.reset();
        engine.reset();
        session.reset();
    }

#ifdef Q_OS_MACOS
    void defaultViewer()
    {
        auto *viewer = new FakeDefaultViewer(window);
        window->setProperty("defaultViewer", QVariant::fromValue<QObject *>(viewer));
        auto *button = window->findChild<QQuickItem *>("makeDefault");
        QVERIFY(button);
        QVERIFY(viewer->formats().isEmpty());
        QVERIFY(QMetaObject::invokeMethod(window, "showSettings"));
        QTRY_COMPARE(viewer->formats().size(), 2);
        QVERIFY(viewer->requests.isEmpty());
        // Render the pending layout before clicking items that were just populated.
        QVERIFY(!window->grabWindow().isNull());
        click("makeDefault");
        auto *menu = window->findChild<QObject *>("makeDefaultMenu");
        QVERIFY(menu);
        QTRY_VERIFY(menu->property("opened").toBool());
        QVERIFY(!window->grabWindow().isNull());
        click("makeDefaultOption0");
        QTRY_VERIFY(!menu->property("visible").toBool());
        QTRY_COMPARE(viewer->requests, QStringList{"public.jpeg"});
        QVERIFY(!button->isEnabled());
        viewer->makeDefault("PNG");
        viewer->finished(); // Declined.
        QCOMPARE(viewer->requests.size(), 1);
        QCOMPARE(viewer->formats().size(), 2);
        QVERIFY(viewer->status().contains("JPEG"));

        QVERIFY(!window->grabWindow().isNull());
        click("makeDefault");
        QTRY_VERIFY(menu->property("opened").toBool());
        QVERIFY(!window->grabWindow().isNull());
        click("makeDefaultOption1");
        QTRY_COMPARE(viewer->requests.size(), 2);
        QCOMPARE(viewer->requests.last(), "public.png");
        viewer->remaining->remove("PNG");
        viewer->finished();
        QCOMPARE(viewer->formats(), QStringList{"JPEG"});
        viewer->makeDefault("PNG");
        viewer->remaining->clear(); // Changed externally while Settings was open.
        viewer->makeDefault("JPEG");
        QVERIFY(!button->isEnabled());
        QVERIFY(viewer->status().contains("all supported"));
        QCOMPARE(viewer->requests.size(), 2);
        viewer->remaining.reset();
        viewer->refresh();
        QVERIFY(viewer->status().contains("Couldn’t check"));
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!window->property("modalOpen").toBool());
    }

    void offerDefaultQuietly()
    {
        const auto attach = [&] {
            auto *viewer = new FakeDefaultViewer(window);
            window->setProperty("defaultViewer", QVariant::fromValue<QObject *>(viewer));
            return viewer;
        };
        const auto photo = QStringLiteral(SAMPLE_DIR "/IMG_2846.jpg");
        const auto today = QDate::currentDate().toString(Qt::ISODate);
        auto *accept = window->findChild<QQuickItem *>("acceptDefault");
        auto *film = window->findChild<QQuickItem *>("filmstrip");
        auto *choose = window->findChild<QQuickItem *>("chooseDefault");
        auto *menu = window->findChild<QObject *>("chooseDefaultMenu");
        QVERIFY(accept && film && choose && menu);
        const auto settled = [&] { return accept->isVisible() && qFuzzyCompare(accept->parentItem()->opacity(), 1); };

        auto *viewer = attach();
        viewer->offerFor(photo); // The first visit only looks around.
        viewer->offerFor(photo);
        QVERIFY(viewer->offer().isEmpty());
        QSettings().clear();
        attach(); // A first visit counts even if no question was due in it.

        // A later visit asks once the photo has been open for a moment.
        viewer = attach();
        open(photo);
        QVERIFY(viewer->offer().isEmpty() && !accept->isVisible());
        QTRY_COMPARE(viewer->offer(), "ask");
        QTRY_VERIFY(settled());
        QVERIFY(film->isVisible()); // The photos stay on both sides.
        QCOMPARE(choose->property("text").toString(), "JPEG");
        QVERIFY(viewer->requests.isEmpty());
        QCOMPARE(QSettings().value("defaultOffers/JPEG").toString(), today);
        if (qEnvironmentVariableIsSet("SHOTVIEW_CAPTURE")) {
            QTest::qWait(500);
            QVERIFY(window->grabWindow().save("default-offer.png"));
        }
        click("acceptDefault");
        QCOMPARE(viewer->offer(), "waiting");
        QVERIFY(!film->isVisible() && !accept->isVisible()); // Nothing competes with the macOS window.
        QCOMPARE(viewer->requests, QStringList{"public.jpeg"});
        viewer->remaining->remove("JPEG");
        viewer->finished();
        QCOMPARE(viewer->offer(), "done");
        QCOMPARE(viewer->requests.size(), 1); // One format at a time.
        QVERIFY(film->isVisible());
        QTest::keyClick(window, Qt::Key_Escape);
        QVERIFY(viewer->offer().isEmpty() && window->isVisible());
        viewer->offerFor("other.png");
        QVERIFY(viewer->offer().isEmpty()); // One question per visit.

        // Declined in macOS: never again for that format, but others may still ask.
        viewer = attach();
        viewer->offerFor("other.png");
        QCOMPARE(viewer->offer(), "ask");
        QCOMPARE(viewer->offerFormat(), "PNG");
        viewer->acceptOffer("PNG");
        viewer->finished();
        QVERIFY(viewer->offer().isEmpty());
        viewer = attach();
        viewer->offerFor("other.png");
        QVERIFY(viewer->offer().isEmpty());

        // Ignored or not now: it returns once, on another day.
        QSettings().setValue("defaultOffers/JPEG", today);
        viewer = attach();
        viewer->offerFor(photo);
        QVERIFY(viewer->offer().isEmpty());
        QSettings().setValue("defaultOffers/JPEG", "2026-01-01");
        viewer->offerFor(photo);
        QCOMPARE(viewer->offer(), "ask");
        QTRY_VERIFY(settled());
        // Another format can be chosen instead.
        click("chooseDefault");
        QTRY_VERIFY(menu->property("opened").toBool());
        QVERIFY(!window->grabWindow().isNull());
        click("chooseDefaultOption1");
        QTRY_VERIFY(!menu->property("visible").toBool());
        QCOMPARE(choose->property("text").toString(), "PNG");
        click("declineDefault");
        QVERIFY(viewer->offer().isEmpty() && viewer->requests.isEmpty() && window->isVisible());
        QCOMPARE(QSettings().value("defaultOffers/JPEG").toString(), "closed");

        viewer = attach();
        viewer->offerFor("clip.mov");
        QVERIFY(viewer->offer().isEmpty());
    }

    void seeTheRest()
    {
        qputenv("APP_SANDBOX_CONTAINER_ID", "test");
        const auto cleanup = qScopeGuard([] {
            qunsetenv("APP_SANDBOX_CONTAINER_ID");
            QSettings().clear();
        });
        QTemporaryDir folder;
        for (auto name : {"a.jpg", "b.jpg", "c.jpg"})
            QVERIFY(QFile::copy(QStringLiteral(SAMPLE_DIR "/IMG_2845.jpg"), folder.filePath(name)));
        auto *offer = window->findChild<QQuickItem *>("seeTheRest");
        auto *film = window->findChild<QQuickItem *>("filmstrip");
        QVERIFY(offer && film);
        QSignalSpy asked(session.get(), &ViewerSession::folderAccessRequested);
        open(folder.filePath("b.jpg"));
        QTRY_VERIFY(offer->isVisible());
        QVERIFY(!film->isVisible());
        QVERIFY(session->error().isEmpty());
        QVERIFY(asked.isEmpty()); // Nothing opens by itself.
        // The default viewer question waits for a visit with a filmstrip.
        QSettings().setValue("visitedBefore", true);
        auto *early = new FakeDefaultViewer(window);
        window->setProperty("defaultViewer", QVariant::fromValue<QObject *>(early));
        QTest::qWait(2300);
        QVERIFY(early->offer().isEmpty());
        QTest::mouseMove(window, {200, 300}); // Wake the controls, which fade when idle.
        QTRY_VERIFY(offer->isVisible());
        if (qEnvironmentVariableIsSet("SHOTVIEW_CAPTURE")) {
            QTest::qWait(300);
            QVERIFY(window->grabWindow().save("see-the-rest.png"));
        }

        click("seeTheRest");
        QCOMPARE(asked.size(), 1);
        QVERIFY(!offer->isVisible() && !film->isVisible()); // No filmstrip while macOS asks.
        session->allowFolder({});
        QVERIFY(offer->isVisible() && !film->isVisible());

        click("seeTheRest");
        session->allowFolder(QUrl::fromLocalFile(folder.path()));
        QTRY_VERIFY(film->isVisible());
        QCOMPARE(film->property("count").toInt(), 3);
        for (int i = 0; i < 4 && qEnvironmentVariableIsSet("SHOTVIEW_CAPTURE"); ++i) {
            QVERIFY(window->grabWindow().save(QString("reveal-%1.png").arg(i)));
            QTest::qWait(120);
        }
        QTRY_VERIFY(!offer->isVisible());
        QTRY_COMPARE(film->property("revealed").toReal(), 1.);

        // The folder window was this visit's question.
        auto *viewer = new FakeDefaultViewer(window);
        QSettings().setValue("visitedBefore", true);
        window->setProperty("defaultViewer", QVariant::fromValue<QObject *>(viewer));
        QTest::qWait(2300);
        QVERIFY(viewer->offer().isEmpty());
    }
#endif

    void swipeFilmstrip()
    {
        QTemporaryDir folder;
        for (int i = 10; i < 50; ++i)
            QVERIFY(QFile::copy(QStringLiteral(SAMPLE_DIR "/IMG_2845.jpg"), folder.filePath(QString("%1.jpg").arg(i))));
        open(folder.filePath("10.jpg"));
        auto *film = window->findChild<QQuickItem *>("filmstrip");
        QVERIFY(film);
        QTRY_COMPARE(session->count(), 40);
        QTRY_VERIFY(film->isVisible());
        // Photos beyond the strip are loaded before a swipe brings them in.
        const int beyond = film->property("neighbors").toInt() + 3;
        QTRY_VERIFY(std::ranges::any_of(film->property("contentItem").value<QQuickItem *>()->childItems(),
                                        [&](QQuickItem *tile) {
            const auto *picture = tile->property("contentItem").value<QQuickItem *>();
            return tile->property("index") == beyond && picture && picture->property("status") == 1;
        }));
        const auto middle = film->mapToScene(film->boundingRect().center()).toPoint();
        const auto swipe = [&](int pixels, Qt::ScrollPhase phase) {
            QTest::wheelEvent(window, middle, {pixels * 2, 0}, {pixels, 0}, Qt::NoModifier, phase);
        };

        // Momentum left over from another gesture does nothing.
        swipe(-320, Qt::ScrollMomentum);
        QCOMPARE(session->index(), 0);

        // Every bit of a fast swipe counts, and it glides on after the fingers lift.
        swipe(0, Qt::ScrollBegin);
        for (int i = 0; i < 10; ++i)
            swipe(-32, Qt::ScrollUpdate);
        QCOMPARE(session->index(), 10);
        swipe(-160, Qt::ScrollMomentum);
        QCOMPARE(session->index(), 15);
        // Stops at the last photo, even when the swipe goes further.
        swipe(-3200, Qt::ScrollMomentum);
        QCOMPARE(session->index(), 39);

        // One click of a mouse wheel is still one photo.
        QTest::qWait(250);
        QTest::wheelEvent(window, middle, {0, 120});
        QCOMPARE(session->index(), 38);
    }

    void settingsPanel()
    {
        auto *panel = window->findChild<QObject *>("settings");
        auto *heading = window->findChild<QQuickItem *>("settingsHeading");
        auto *slider = window->findChild<QQuickItem *>("settingsDim");
        QVERIFY(panel && heading && slider);
        if (qEnvironmentVariableIsSet("SHOTVIEW_CAPTURE"))
            open(QStringLiteral(SAMPLE_DIR "/IMG_2845.jpg"));
        QVERIFY(QMetaObject::invokeMethod(window, "showSettings"));
        QTRY_VERIFY(panel->property("visible").toBool());

        for (const auto *section : {"General", "Browsing", "Slideshow", "Viewing"}) {
            click((QByteArray("settings") + section).constData());
            QCOMPARE(heading->property("text").toString(), QString::fromLatin1(section));
            if (qEnvironmentVariableIsSet("SHOTVIEW_CAPTURE"))
                QVERIFY(window->grabWindow().save(QString("settings-%1.png").arg(section)));
            if (QByteArray(section) == "Browsing") {
                auto *toggle = window->findChild<QQuickItem *>("settingsLoop");
                QVERIFY(toggle && toggle->isVisible());
                QVERIFY(!window->grabWindow().isNull());
                toggle->forceActiveFocus();
                QTest::keyClick(window, Qt::Key_Space);
                QVERIFY(session->loop());
                QTest::keyClick(window, Qt::Key_Space);
                QVERIFY(!session->loop());
                QTest::mouseClick(window, Qt::LeftButton, {},
                                  toggle->mapToScene({toggle->width() * .75, toggle->height() / 2}).toPoint());
                QVERIFY(session->loop());
            }
        }
        session->setDim(41);
        slider->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_Left);
        QCOMPARE(session->dim(), 40);
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!panel->property("visible").toBool());
        QVERIFY(QMetaObject::invokeMethod(window, "showSettings"));
        QTRY_VERIFY(panel->property("visible").toBool());
        QCOMPARE(heading->property("text").toString(), QStringLiteral("Viewing"));
        click("settingsClose");
        QTRY_VERIFY(!panel->property("visible").toBool());
    }

    void emptyViewer()
    {
        auto *button = window->findChild<QQuickItem *>("openPhoto");
        QVERIFY(button);
        QTRY_VERIFY(button->isVisible());
        QVERIFY(!window->findChild<QQuickItem *>("openPhotos")->isVisible());
        QSignalSpy closed(session.get(), &ViewerSession::closeRequested);
        // The badge is not backdrop, so clicking it must not close the viewer.
        QTest::mouseClick(window, Qt::LeftButton, {},
                          button->mapToScene(QPointF(button->width() / 2, -80)).toPoint());
        QCOMPARE(closed.count(), 0);
        open(QStringLiteral(SAMPLE_DIR "/IMG_2846.jpg"));
        QVERIFY(!button->isVisible());
    }

    void fillEachDisplay()
    {
        open(QStringLiteral(SAMPLE_DIR "/IMG_2846.jpg"));
        auto *start = window->screen();
        auto screens = start->virtualSiblings();
        screens.removeAll(start);
        screens.append(start);
        auto *stage = window->findChild<QQuickItem *>("photoStage");
        auto *photo = window->findChild<QQuickItem *>("mainPhoto");
        QVERIFY(stage && photo);
        for (auto *screen : screens) {
            const auto bounds = screen->geometry();
            window->setGeometry(bounds.adjusted(40, 40, -40, -40));
            QTRY_COMPARE(window->screen(), screen);
            QTRY_COMPARE(window->geometry(), bounds);
            QTRY_COMPARE(stage->size(), QSizeF(bounds.size()));
            QTRY_COMPARE(photo->mapToScene(photo->boundingRect().center()), stage->boundingRect().center());
            QTest::keyClick(window, Qt::Key_F);
            QCOMPARE(window->geometry(), bounds);
            QTest::keyClick(window, Qt::Key_F);
            qInfo() << "Verified photo and overlay on" << bounds;
        }
    }

    void browseAndPlay()
    {
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        QVERIFY(QDir(folder.path()).mkdir("nested"));
        for (const auto name : {"1.jpg", "2.jpg", "10.jpg", "nested/3.jpg"})
            QVERIFY(replaceFile(folder.filePath(name), first));
        open(folder.filePath("2.jpg"));
        QTRY_COMPARE(session->count(), 3);
        QCOMPARE(session->index(), 1);
        QTest::keyClick(window, Qt::Key_Left);
        QTest::keyClick(window, Qt::Key_Left);
        QCOMPARE(session->fileName(), "1.jpg");
        QTest::keyClick(window, Qt::Key_G);
        QVERIFY(window->property("grid").toBool());
        QTest::keyClick(window, Qt::Key_Right);
        QTest::keyClick(window, Qt::Key_Return);
        QVERIFY(!window->property("grid").toBool());
        QTRY_VERIFY(!session->busy());
        QCOMPARE(session->fileName(), "2.jpg");
        QTest::keyClick(window, Qt::Key_I);
        QTRY_VERIFY(window->property("modalOpen").toBool());
        QVERIFY(session->details().contains("2.jpg"));
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!window->property("modalOpen").toBool());
        session->setInterval(1);
        QTest::keyClick(window, Qt::Key_Space);
        QVERIFY(session->playing());
        QTRY_COMPARE_WITH_TIMEOUT(session->fileName(), "10.jpg", 3000);
        QTRY_VERIFY_WITH_TIMEOUT(!session->playing(), 3000);
        QTest::keyClick(window, Qt::Key_Right);
        QCOMPARE(session->fileName(), "10.jpg");
        for (const auto name : {"1.jpg", "2.jpg", "10.jpg", "nested/3.jpg"})
            QCOMPARE(contents(folder.filePath(name)), first);
    }

    void favoriteAndRotationAcrossRestart()
    {
        const auto path = dir.filePath("favorite.jpg");
        QVERIFY(replaceFile(path, first));
        open(path);
        QTest::keyClick(window, Qt::Key_H);
        QVERIFY(session->favorite());
        QTest::keyClick(window, Qt::Key_R);
        QCOMPARE(contents(path), first);
        QTest::keySequence(window, QKeySequence::Save);
        QTRY_VERIFY(!session->busy() && session->rotation() == 0);
        QCOMPARE(QImageReader(path).transformation(), QImageIOHandler::TransformationRotate90);
        const auto saved = contents(path);
        QVERIFY(saved.endsWith(first.mid(first.indexOf(QByteArray::fromHex("ffda")))));
        QSignalSpy close(session.get(), &ViewerSession::closeRequested);
        QTest::keyClick(window, Qt::Key_Escape);
        QCOMPARE(close.count(), 1);
        cleanup();
        init();
        open(path);
        QVERIFY(session->favorite());
        QCOMPARE(session->imageSize(), QSize(48, 96));
        QTest::keyClick(window, Qt::Key_H);
        QVERIFY(!session->favorite());
        QCOMPARE(contents(path), saved);
    }

    void confirmAndCancelTrash()
    {
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        const auto path = folder.filePath("ShotView disposable test.jpg");
        QVERIFY(replaceFile(path, first));
        open(path);
        QTest::keyClick(window, Qt::Key_Backspace);
        QTRY_VERIFY(window->property("modalOpen").toBool());
        if (qEnvironmentVariableIsSet("SHOTVIEW_CAPTURE"))
            QVERIFY(window->grabWindow().save("confirm-trash.png"));
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!window->property("modalOpen").toBool());
        QCOMPARE(contents(path), first);
        if (qEnvironmentVariableIntValue("SHOTVIEW_TEST_TRASH") == 1) {
            QCOMPARE(session->path(), path);
            QTest::keyClick(window, Qt::Key_Delete);
            QTRY_VERIFY(window->property("modalOpen").toBool());
            // Return confirms even though Cancel has focus, as in a macOS dialog.
            QTest::keyClick(window, Qt::Key_Return);
            QTRY_COMPARE(session->count(), 0);
            QVERIFY(!QFile::exists(path));
            QVERIFY(window->findChild<QQuickItem *>("openPhoto")->isVisible());
        }
    }

    void trashWithoutAsking()
    {
        if (qEnvironmentVariableIntValue("SHOTVIEW_TEST_TRASH") != 1)
            QSKIP("Set SHOTVIEW_TEST_TRASH=1 to exercise the system Trash");
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        const auto name = QString("ShotView %1.jpg").arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
        const auto path = folder.filePath(name);
        QVERIFY(replaceFile(path, first));
        open(path);
        session->setConfirmTrash(false);
        QTest::keyClick(window, Qt::Key_Delete);
        QVERIFY(!window->property("modalOpen").toBool());
        QTRY_COMPARE(session->count(), 0);
        QVERIFY(!QFile::exists(path));
#ifdef Q_OS_MACOS
        QCOMPARE(contents(QDir::home().filePath(".Trash/" + name)), first);
#endif
    }

    void tenThousandPhotos()
    {
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        for (int i = 1; i <= 10000; ++i) {
            QFile file(folder.filePath(QString::number(i) + ".jpg"));
            QVERIFY(file.open(QIODevice::WriteOnly));
            auto bytes = first;
            const auto number = QByteArray::number(i).rightJustified(5, '0');
            bytes.insert(2, QByteArray::fromHex("fffe0007") + number);
            QCOMPARE(file.write(bytes), bytes.size());
        }
        open(folder.filePath("9999.jpg"));
        QTRY_COMPARE_WITH_TIMEOUT(session->count(), 10000, 30000);
        QCOMPARE(session->index(), 9998);
        QTest::keyClick(window, Qt::Key_Right);
        QTest::keyClick(window, Qt::Key_Right);
        QCOMPARE(session->fileName(), "10000.jpg");
        QTest::keyClick(window, Qt::Key_G);
        QTest::keyClick(window, Qt::Key_Left);
        QTest::keyClick(window, Qt::Key_Return);
        QTRY_VERIFY(!session->busy() && !session->imageSource().isEmpty());
        QCOMPARE(session->fileName(), "9999.jpg");
        const auto *strip = window->findChild<QQuickItem *>("filmstrip");
        QTRY_COMPARE(strip->property("currentIndex").toInt(), 9998);
    }

    void replacement_data()
    {
        QTest::addColumn<bool>("trash");
        QTest::newRow("save") << false;
        QTest::newRow("trash") << true;
    }

    void replacement()
    {
        QFETCH(bool, trash);
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        const auto path = folder.filePath("target.jpg");
        QVERIFY(replaceFile(path, first));
        open(path);
        const auto before = QFileInfo(path).lastModified();
        QTest::keyClick(window, Qt::Key_R);
        QVERIFY(session->canSave());
        if (trash) {
            QTest::keyClick(window, Qt::Key_Backspace);
            QTRY_VERIFY(window->property("modalOpen").toBool());
        }
        QVERIFY(replaceFile(path, second));
        QCOMPARE(QFileInfo(path).lastModified(), before);
        QCOMPARE(second.size(), first.size());
        if (trash)
            click("confirmTrash");
        else
            QTest::keySequence(window, QKeySequence::Save);
        QTRY_VERIFY_WITH_TIMEOUT(session->error().startsWith("Photo changed"), 1000);
        QCOMPARE(contents(path), second);
        // Asking again must not act on a photo the user has not seen.
        if (trash)
            session->trash();
        else
            session->save();
        QVERIFY(session->error().startsWith("Photo changed"));
        QCOMPARE(contents(path), second);
        QCOMPARE(session->errorAction(), "Reload");
        click("toastAction");
        QTRY_VERIFY(!session->busy() && !session->imageSource().isEmpty());
        QVERIFY(session->error().isEmpty());
        QCOMPARE(session->rotation(), 0);
        QVERIFY(!session->canSave());
        std::unique_ptr<QQuickImageProvider> provider(session->imageProvider());
        const auto frame = provider->requestImage("current/test", nullptr, {});
        QVERIFY(frame.pixelColor(0, 0).blue() > 240);
    }

    void saveTaggedPhoto()
    {
        QTemporaryDir folder;
        const auto path = folder.filePath("tagged.jpg");
        QVERIFY(replaceFile(path, first));
        open(path);
        QTest::keyClick(window, Qt::Key_R);
        // Like a Finder tag, this updates the file version without touching the contents.
        const Photo before(path);
        QTest::qWait(20);
        QVERIFY(QFile::setPermissions(path, QFile::permissions(path)));
#ifdef Q_OS_MACOS
        QVERIFY(!before.unchanged());
#endif
        session->save();
        QVERIFY2(session->error().isEmpty(), qPrintable(session->error()));
        QCOMPARE(QImageReader(path).transformation(), QImageIOHandler::TransformationRotate90);
    }

    void zoomIntoReplacement()
    {
        QTemporaryDir folder;
        const auto path = folder.filePath("large.jpg");
        QImage image(6000, 3000, QImage::Format_RGB32);
        image.fill(Qt::red);
        QVERIFY(image.save(path));
        open(path);
        image.fill(Qt::blue);
        QVERIFY(image.save(path));
        QSignalSpy failed(session.get(), &ViewerSession::failed);
        session->zoomed(true);
        QTRY_VERIFY(!session->busy());
        QVERIFY(failed.isEmpty());
        std::unique_ptr<QQuickImageProvider> provider(session->imageProvider());
        const auto frame = provider->requestImage("current/test", nullptr, {});
        QCOMPARE(frame.size(), image.size());
        QVERIFY(frame.pixelColor(0, 0).blue() > 240);

        // A replacement that cannot be shown must not leave the old photo on screen.
        open(path);
        QVERIFY(replaceFile(path, "broken"));
        session->zoomed(true);
        QTRY_VERIFY(!session->busy());
        QCOMPARE(session->error(), "Couldn’t open this photo");
        QVERIFY(session->imageSource().isEmpty());
        session->trash();
        QCOMPARE(contents(path), "broken");
    }

    void missingPhoto()
    {
        QTemporaryDir folder;
        const auto path = folder.filePath("gone.jpg");
        QVERIFY(replaceFile(path, first));
        open(path);
        QVERIFY(QFile::remove(path));
        session->trash();
        QCOMPARE(session->error(), "Photo not found");
        QVERIFY(session->errorAction().isEmpty());
    }

    void closeToast()
    {
        const auto path = dir.filePath("toast.jpg");
        QVERIFY(replaceFile(path, first));
        open(path);
        auto *toast = window->findChild<QQuickItem *>("toast");
        const auto *text = window->findChild<QQuickItem *>("toastText");
        QVERIFY(toast && text);
        const auto show = [&] {
            session->openPath(dir.filePath("notes.txt"));
            QTRY_VERIFY(toast->isVisible());
            QCOMPARE(text->property("text").toString(), "This file type isn’t supported");
            QVERIFY(!window->findChild<QQuickItem *>("toastAction")->isVisible());
        };
        QSignalSpy closed(session.get(), &ViewerSession::closeRequested);
        show();
        QTest::keyClick(window, Qt::Key_Escape);
        QVERIFY(session->error().isEmpty());
        QVERIFY(closed.isEmpty());
        show();
        click("toastClose");
        QVERIFY(session->error().isEmpty());
        QTRY_VERIFY(!toast->isVisible());

        toast->setProperty("lifetime", 100);
        show();
        QTest::mouseMove(window, toast->mapToScene({5, 20}).toPoint());
        QTest::qWait(300);
        QVERIFY(!session->error().isEmpty());
        QTest::mouseMove(window, {5, 5});
        QTRY_VERIFY(session->error().isEmpty());
    }

    void reopenChangedPhoto()
    {
        const auto path = dir.filePath("changed.jpg");
        QVERIFY(replaceFile(path, first));
        open(path);
        QTest::keyClick(window, Qt::Key_R);
        open(path);
        QCOMPARE(session->rotation(), 90);
        QVERIFY(QFile::remove(path));
        QVERIFY(QFile::copy(QStringLiteral(SAMPLE_DIR "/IMG_2846.jpg"), path));
        QTest::keySequence(window, QKeySequence::Save);
        QTRY_VERIFY_WITH_TIMEOUT(!session->error().isEmpty(), 1000);
        open(path);
        QCOMPARE(session->rotation(), 0);
        QVERIFY(!session->canSave());
        QCOMPARE(contents(path), contents(QStringLiteral(SAMPLE_DIR "/IMG_2846.jpg")));
    }

    void recoverDamagedPhoto()
    {
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        const auto path = folder.filePath("bad.jpg");
        QVERIFY(replaceFile(path, "broken"));
        session->openPath(path);
        QTRY_VERIFY(!session->error().isEmpty());
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(session->error().isEmpty());
        auto *openButton = window->findChild<QQuickItem *>("openPhotos");
        QVERIFY(openButton);
        QTRY_VERIFY(!window->findChild<QQuickItem *>("filmstrip")->isVisible());
        QVERIFY(openButton->isVisible() && openButton->isEnabled());
        QVERIFY(replaceFile(path, first));
        click("retryPhoto");
        QTRY_VERIFY(!session->busy() && !session->imageSource().isEmpty());
        QVERIFY(!openButton->isVisible());
    }

    void recoverEmptyFolder()
    {
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        session->openFolder(QUrl::fromLocalFile(folder.path()));
        QTRY_VERIFY(!session->error().isEmpty());
        QVERIFY(replaceFile(folder.filePath("arrived.jpg"), second));
        session->openFolder(QUrl::fromLocalFile(folder.path()));
        QTRY_COMPARE(session->fileName(), "arrived.jpg");
        QTRY_VERIFY(!session->busy() && !session->imageSource().isEmpty());
        QVERIFY(session->error().isEmpty());
    }
};

QTEST_MAIN(EndToEndTest)
#include "tst_e2e.moc"
