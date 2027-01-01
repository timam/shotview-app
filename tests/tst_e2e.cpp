#include "viewerfixture.h"
#include "core/viewport.h"
#include "imaging/cameras.h"
#include "map/placemap.h"
#include "platform/desktop.h"
#include "rawfixture.h"
#include "tileserver.h"
#ifdef Q_OS_MACOS
#include "platform/macos/defaultviewer.h"
#include "platform/macos/openin.h"
#endif

#include <algorithm>

#include <QAccessible>
#include <QBuffer>
#include <QClipboard>
#include <QDate>
#include <QDesktopServices>
#include <QImageReader>
#include <QMimeData>
#include <QPainter>
#include <QQuickItem>
#include <QSaveFile>
#include <QScopeGuard>
#include <QScreen>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QStyleHints>
#include <QTemporaryDir>
#include <QTest>
#include <QUuid>
#include <QtQuickTest/quicktest.h>

#ifdef Q_OS_MACOS
#include <atomic>
#include <dirent.h>
#include <dlfcn.h>
#include <functional>

namespace {
// While set, the first look into any folder waits, as it does while macOS asks the user.
std::atomic<bool> macosAsks = false;
std::atomic<int> foldersWaiting = 0;
}

// Replaces the system call only for the code linked into this test, not for Qt.
extern "C" DIR *opendir(const char *path)
{
    static const auto system = reinterpret_cast<DIR *(*)(const char *)>(dlsym(RTLD_NEXT, "opendir"));
    if (macosAsks) {
        ++foldersWaiting;
        macosAsks.wait(true);
        --foldersWaiting;
    }
    return system(path);
}
#endif

namespace {
#ifdef Q_OS_MACOS
class FakeDefaultViewer final : public DefaultViewer
{
public:
    using DefaultViewer::DefaultViewer;
    using DefaultViewer::finished;
    using DefaultViewer::Formats;
    // Formats missing from remaining already open in ShotView.
    Formats known{{"JPEG", "public.jpeg"}, {"PNG", "public.png"}};
    std::optional<Formats> remaining = known;
    QStringList requests;

    std::optional<Available> availableFormats() const override
    {
        if (!remaining)
            return std::nullopt;
        auto own = known;
        own.removeIf([this](const auto &format) { return remaining->contains(format.key()); });
        return Available{*remaining, own};
    }
    void request(const QString &identifier, bool toPreview) override
    {
        requests.append((toPreview ? "Preview " : "") + identifier);
    }
};

class FakeOpenIn final : public OpenIn
{
public:
    using OpenIn::OpenIn;
    using OpenIn::launched;
    QList<App> all{{"com.google.chrome", "Google Chrome", false},
                   {"com.apple.Preview", "Preview", true},
                   {"test.craft", "PhotoCraft", true}};
    // Apps that can't open RAW photos.
    QStringList withoutRaw{"test.craft"};
    QStringList launches;

    QList<App> installed(const QString &photo, const QStringList &added) const override
    {
        auto apps = all;
        if (photo.endsWith(".CR3"))
            apps.removeIf([this](const App &app) { return withoutRaw.contains(app.id); });
        for (const auto &id : added)
            apps.append({id, "Added", false});
        return apps;
    }
    void launch(const QString &photo, const QString &id) override
    {
        launches.append(id + ' ' + QFileInfo(photo).fileName());
    }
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

// Takes the links that would open in the browser.
class LinkCatcher : public QObject
{
    Q_OBJECT
public:
    LinkCatcher() { QDesktopServices::setUrlHandler("https", this, "open"); }
    ~LinkCatcher() override { QDesktopServices::unsetUrlHandler("https"); }
    QList<QUrl> opened;
public slots:
    void open(const QUrl &url) { opened += url; }
};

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
        // A replaced button may still wait to be deleted, so one on screen comes first.
        auto *item = visualItem(window->contentItem(), QString::fromUtf8(name));
        if (!item)
            item = window->findChild<QQuickItem *>(name);
        QVERIFY2(item, name);
        QTRY_VERIFY(item->isVisible() && item->isEnabled());
        // Until its row is laid out, a new button stands at the same place as its neighbors.
        QVERIFY2(QQuickTest::qWaitForPolish(item->window()), name);
        QTest::mouseClick(item->window(), Qt::LeftButton, {},
                          item->mapToScene(item->boundingRect().center()).toPoint());
    }

    void type(const char *text)
    {
        for (; *text; ++text)
            QTest::keyClick(window, *text);
    }

    void open(const QString &path)
    {
        session->openUrl(QUrl::fromLocalFile(path));
        QTRY_VERIFY(!session->busy() && !session->imageSource().isEmpty());
        QTRY_VERIFY(window->findChild<QQuickItem *>("mainPhoto")->isVisible());
    }

    // Opens a photo with its details, in a window of this size, and lets the test choose what they say.
    QQuickItem *openInfo(const QString &path, QSize size)
    {
        open(path);
        desktop.reset(); // Lets the window take a size of its own.
        window->setGeometry({{}, size});
        QTest::keyClick(window, Qt::Key_I);
        auto *info = window->findChild<QQuickItem *>("photoInfo");
        if (!info || !QTest::qWaitFor([&] { return info->opacity() == 1 && window->size() == size; }))
            return nullptr;
        QTest::qWait(300); // Calm browsing, not a rush.
        return info;
    }

    static void tell(QQuickItem *info, const QString &details, const QVariantMap &camera = {}, QPointF place = {},
                     const QString &region = {})
    {
        info->setProperty("camera", camera);
        info->setProperty("place", place);
        info->setProperty("region", region);
        info->setProperty("details", details);
    }

    static QVariantMap camera(const QString &maker, const QString &name, const QString &drawing = {})
    {
        const auto art = Imaging::cameraArt(drawing);
        return {{"maker", maker}, {"name", name}, {"bounds", art.bounds},
                {"lines", drawing.isEmpty() ? QStringList() : QStringList(art.lines.begin(), art.lines.end())}};
    }

    // Gives the viewer a map from a server of the test. Without this there is none, so no test can ask a real one.
    std::unique_ptr<PlaceMap> useMap(const TileServer &server, std::chrono::milliseconds limit = 10s)
    {
        auto map = std::make_unique<PlaceMap>(server.url("/planet"), server.url("/land"), dir.filePath(QUuid::createUuid().toString()),
                                              limit);
        engine->addImageProvider("map", map->imageProvider());
        window->setProperty("placeMap", QVariant::fromValue<QObject *>(map.get()));
        return map;
    }

    // A place on Skye at the peak that every tile of the test server holds, so many tiles further east.
    static QPointF peak(int tiles = 0)
    {
        const double down = (4966.25 / 16384 * 2 - 1) * M_PI;
        return {(7905.5 + tiles) / 16384 * 360 - 180, qRadiansToDegrees(std::atan(std::sinh(-down)))};
    }

    static QString said(QQuickItem *info, const char *name, const char *part = nullptr)
    {
        auto *item = visualItem(info, name);
        if (item && part)
            item = visualItem(item, part);
        return item ? item->property("words").toString() : QString();
    }

    // Where the letters of the first line stand.
    static double letters(QQuickItem *info, const char *name, const char *part = nullptr)
    {
        auto *item = visualItem(info, name);
        if (item && part)
            item = visualItem(item, part);
        return item ? item->mapToItem(info, QPointF(0, item->baselineOffset())).y() : -1;
    }

    // Everything with letters, where the letters are.
    static QList<QPair<QString, QRectF>> texts(QQuickItem *info, QQuickItem *parent)
    {
        QList<QPair<QString, QRectF>> found;
        for (auto *child : parent->childItems()) {
            if (!child->isVisible())
                continue;
            const auto words = child->property("words").toString();
            if (!words.isEmpty()) {
                const auto size = child->property("font").value<QFont>().pixelSize();
                const QRectF box(0, child->baselineOffset() - .7 * size, child->property("contentWidth").toReal(),
                                 child->property("contentHeight").toReal() - child->baselineOffset() + .7 * size
                                     - .25 * size);
                found.append({words, child->mapRectToItem(info, box)});
            }
            found += texts(info, child);
        }
        return found;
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
        auto *panel = window->findChild<QObject *>("settings");
        const auto light = [&](const char *name) {
            auto *pane = visualItem(window->contentItem(), name);
            return pane ? pane->property("light").toReal() : -1;
        };
        QVERIFY(QMetaObject::invokeMethod(window, "showSettings"));
        QTRY_VERIFY(panel->property("opened").toBool());
        QCOMPARE(viewer->formats().size(), 2);
        QVERIFY(viewer->requests.isEmpty());
        QCOMPARE(light("formatJPEGPane"), 0);
        click("formatJPEGPane");
        QCOMPARE(viewer->requests, QStringList{"public.jpeg"});
        // Nothing else changes while macOS asks.
        QTRY_COMPARE(light("formatJPEGPane"), .5);
        click("frame1");
        click("formatPNGPane");
        QCOMPARE(panel->property("at").toInt(), 0);
        viewer->makeDefault("PNG");
        viewer->finished(); // Declined.
        QCOMPARE(viewer->requests.size(), 1);
        QCOMPARE(viewer->formats().size(), 2);
        QVERIFY(viewer->status().contains("JPEG") );
        QTRY_COMPARE(light("formatJPEGPane"), 0);

        click("formatPNGPane");
        QCOMPARE(viewer->requests.last(), "public.png");
        viewer->remaining->remove("PNG");
        viewer->finished();
        QCOMPARE(viewer->formats(), QStringList{"JPEG"});
        QTRY_COMPARE(light("formatPNGPane"), 1);
        // A second click gives it back.
        click("formatPNGPane");
        QCOMPARE(viewer->requests.last(), "Preview public.png");
        viewer->finished();
        QTRY_COMPARE(light("formatPNGPane"), 1);
        viewer->remaining->clear(); // Changed externally while Preferences was open.
        viewer->makeDefault("JPEG");
        QVERIFY(viewer->status().contains("all supported"));
        QCOMPARE(viewer->requests.size(), 3);
        viewer->remaining.reset();
        viewer->refresh();
        QVERIFY(viewer->status().contains("Couldn’t check"));
        QVERIFY(!visualItem(window->contentItem(), "formatJPEGPane"));
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!window->property("modalOpen").toBool());
    }

    void openInAnotherApp()
    {
        const auto path = dir.filePath("open in.jpg");
        QVERIFY(replaceFile(path, first));
        auto *openIn = new FakeOpenIn(window);
        window->setProperty("openIn", QVariant::fromValue<QObject *>(openIn));
        open(path);
        auto *list = window->findChild<QObject *>("openInList");
        const auto opened = [&] { return list->property("opened").toBool(); };
        QVERIFY(openIn->usual().isEmpty());
        QVERIFY(!visualItem(window->contentItem(), "openInMore"));

        // The first time, the empty place opens the list, photo apps first.
        click("openInButton");
        QTRY_VERIFY(opened());
        QStringList names;
        for (const auto &app : openIn->apps())
            names.append(app.toMap().value("name").toString());
        QCOMPARE(names, QStringList({"PhotoCraft", "Preview", "Google Chrome"}));
        // The list shows each app's icon in its own colors.
        auto *icon = visualItem(window->contentItem(), "openIn0")->property("contentItem").value<QQuickItem *>()->childItems().constFirst();
        QCOMPARE(icon->property("source").toUrl(), QUrl("image://apps/color/test.craft"));
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!list->property("visible").toBool());
        QVERIFY(openIn->launches.isEmpty());

        // The first choice opens the photo and becomes the usual app.
        QTest::keyClick(window, Qt::Key_E);
        QTRY_VERIFY(opened());
        click("openIn0");
        QTRY_VERIFY(!list->property("visible").toBool());
        QCOMPARE(openIn->launches, QStringList{"test.craft open in.jpg"});
        QCOMPARE(openIn->usual().value("name").toString(), "PhotoCraft");
        QCOMPARE(visualItem(window->contentItem(), "openInIcon")->property("source").toUrl(), QUrl("image://apps/test.craft"));
        QTest::keyClick(window, Qt::Key_E);
        click("openInButton");
        QCOMPARE(openIn->launches.size(), 3);
        QVERIFY(!list->property("visible").toBool());

        // Another app opens it this time only. Typing finds it.
        QTest::keyClick(window, Qt::Key_E, Qt::ShiftModifier);
        QTRY_VERIFY(opened());
        type("chr");
        QCOMPARE(list->property("rows").toList().size(), 1);
        QTest::keyClick(window, Qt::Key_Return);
        QTRY_VERIFY(!list->property("visible").toBool());
        QCOMPARE(openIn->launches.last(), "com.google.chrome open in.jpg");
        QCOMPARE(openIn->usual().value("id").toString(), "test.craft");
        QCOMPARE(contents(path), first);

        // The dot changes the usual app and opens nothing.
        click("openInMore");
        QTRY_VERIFY(opened());
        click("openInDot1");
        QCOMPARE(openIn->usual().value("id").toString(), "com.apple.Preview");
        QCOMPARE(openIn->launches.size(), 4);
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!list->property("visible").toBool());

        // The choice outlives ShotView, and a deleted app leaves its place empty again.
        FakeOpenIn next;
        next.setPhoto(path);
        QCOMPARE(next.usual().value("id").toString(), "com.apple.Preview");
        next.all.removeAt(1);
        next.refresh();
        QVERIFY(next.usual().isEmpty());

        openIn->launched("com.apple.Preview", false);
        QVERIFY(session->error().contains("Preview"));
    }

    void openInSettlesRotationFirst()
    {
        const auto path = dir.filePath("turned.jpg");
        QVERIFY(replaceFile(path, first));
        auto *openIn = new FakeOpenIn(window);
        window->setProperty("openIn", QVariant::fromValue<QObject *>(openIn));
        open(path);
        openIn->makeUsual("test.craft");
        QTest::keyClick(window, Qt::Key_R);
        QTest::keyClick(window, Qt::Key_E);
        QVERIFY(window->property("asking").toBool());
        QVERIFY(openIn->launches.isEmpty());
        QTest::keyClick(window, Qt::Key_Escape);
        QVERIFY(!window->property("asking").toBool());
        QVERIFY(openIn->launches.isEmpty());

        // Opening it as it was saved keeps the rotation here.
        QTest::keyClick(window, Qt::Key_E);
        click("openUnrotated");
        QCOMPARE(openIn->launches.size(), 1);
        QCOMPARE(session->rotation(), 90);
        QCOMPARE(contents(path), first);

        QTest::keyClick(window, Qt::Key_E);
        click("saveAndOpen");
        QCOMPARE(openIn->launches.size(), 2);
        QCOMPARE(QImageReader(path).transformation(), QImageIOHandler::TransformationRotate90);
        QVERIFY(!window->property("asking").toBool());
    }

    void openInRemembersRawSeparately()
    {
        FakeOpenIn openIn;
        openIn.setPhoto("/photos/1.jpg");
        openIn.makeUsual("test.craft");
        // PhotoCraft can't open this one, so RAW gets an app of its own.
        openIn.setPhoto("/photos/1.CR3");
        QVERIFY(openIn.usual().isEmpty());
        openIn.makeUsual("com.apple.Preview");
        QCOMPARE(openIn.usual().value("id").toString(), "com.apple.Preview");
        openIn.setPhoto("/photos/2.jpg");
        QCOMPARE(openIn.usual().value("id").toString(), "test.craft");
        // One app is enough when it opens both.
        QSettings().clear();
        openIn.makeUsual("com.apple.Preview");
        openIn.setPhoto("/photos/3.CR3");
        QCOMPARE(openIn.usual().value("id").toString(), "com.apple.Preview");
    }

    void whiteAppIcons()
    {
        // A white symbol on color and a dark one on white both become white, without their background.
        for (const auto &[tile, symbol] : {std::pair{QColor("#22cc55"), QColor(Qt::white)},
                                           std::pair{QColor(Qt::white), QColor("#2060ff")}}) {
            QImage icon(128, 128, QImage::Format_ARGB32_Premultiplied);
            icon.fill(Qt::transparent);
            QPainter painter(&icon);
            painter.fillRect(12, 12, 104, 104, tile);
            painter.fillRect(44, 54, 40, 20, symbol);
            painter.end();
            const auto white = whiteIcon(icon, 40);
            QCOMPARE(white.size(), QSize(40, 40));
            QCOMPARE(white.pixelColor(20, 20), QColor(Qt::white));
            // The symbol fills the width and keeps its shape.
            QVERIFY(white.pixelColor(2, 20).alpha() > 200);
            QCOMPARE(white.pixelColor(20, 4).alpha(), 0);
        }
        // An icon without a background keeps its whole shape, even a black one.
        QImage round(128, 128, QImage::Format_ARGB32_Premultiplied);
        round.fill(Qt::transparent);
        QPainter painter(&round);
        painter.setBrush(Qt::black);
        painter.drawEllipse(10, 10, 100, 100);
        painter.end();
        QVERIFY(whiteIcon(round, 40).pixelColor(20, 20).alpha() > 60);
        QCOMPARE(whiteIcon(round, 40).pixelColor(1, 1).alpha(), 0);
        QCOMPARE(whiteIcon({}, 40).size(), QSize(40, 40));
    }

    void appIconColors()
    {
        AppIconProvider provider;
        const auto colored = [&](const QString &id) {
            const auto icon = provider.requestImage(id, nullptr, {40, 40}).convertToFormat(QImage::Format_ARGB32);
            int count = 0;
            for (int y = 0; y < icon.height(); ++y) {
                for (int x = 0; x < icon.width(); ++x) {
                    const auto color = icon.pixelColor(x, y);
                    count += color.alpha() > 200 && color.saturation() > 60;
                }
            }
            return icon.size() == QSize(40, 40) ? count : -1;
        };
        QVERIFY(colored("color/com.apple.finder") > 100);
        QCOMPARE(colored("com.apple.finder"), 0);
        QCOMPARE(colored("color/test.missing"), 0);
    }

    void openingScreen()
    {
        auto *viewer = new FakeDefaultViewer(window);
        viewer->known = {{"JPEG", "public.jpeg"}, {"HEIC", "public.heic"}, {"PNG", "public.png"},
                         {"TIFF", "public.tiff"}, {"WEBP", "org.webmproject.webp"},
                         {"DNG", "com.adobe.raw-image"}, {"CR3", "com.canon.cr3-raw-image"}};
        viewer->remaining = viewer->known;
        viewer->remaining->remove("HEIC");
        window->setProperty("defaultViewer", QVariant::fromValue<QObject *>(viewer));
        auto *landscape = window->findChild<QQuickItem *>("openPhoto");
        QVERIFY(landscape);
        auto *empty = landscape->parentItem();
        QTRY_VERIFY(landscape->isVisible());
        const auto capture = [&](const QString &name) {
            if (!qEnvironmentVariableIsSet("SHOTVIEW_CAPTURE"))
                return;
            QTest::qWait(1100);
            QVERIFY(window->grabWindow().save("opening-" + name + ".png"));
        };
        QTest::mouseMove(window, {5, 5});
        capture("first");

        // A dragged photo is welcome anywhere, and leaving brings the first words back.
        QMimeData data;
        data.setUrls({QUrl::fromLocalFile(QStringLiteral(SAMPLE_DIR "/IMG_2846.jpg"))});
        QDragEnterEvent enter(QPoint(300, 300), Qt::CopyAction, &data, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(window, &enter);
        QTRY_VERIFY(empty->property("dropping").toBool());
        capture("drop");
        QDragLeaveEvent leave;
        QCoreApplication::sendEvent(window, &leave);
        QTRY_VERIFY(!empty->property("dropping").toBool());

        // Preferences opens over the landscape, which drops its words.
        viewer->remaining = FakeDefaultViewer::Formats{{"PNG", "public.png"}, {"CR3", "com.canon.cr3-raw-image"}};
        QVERIFY(QMetaObject::invokeMethod(window, "showSettings"));
        auto *panel = window->findChild<QObject *>("settings");
        QTRY_VERIFY(panel->property("opened").toBool());
        QVERIFY(empty->property("wordless").toBool());
        capture("preferences");
        // A format ShotView already opens can go back to Preview.
        viewer->requests.clear();
        click("formatHEICPane");
        QCOMPARE(viewer->requests, QStringList{"Preview public.heic"});
        viewer->finished(); // Declined.
        QVERIFY(viewer->defaults().contains("HEIC"));
        QVERIFY(viewer->status().contains("hasn’t changed"));
        click("formatHEICPane");
        viewer->remaining->insert("HEIC", "public.heic");
        viewer->finished();
        QVERIFY(!viewer->defaults().contains("HEIC") && viewer->status().contains("Preview now opens"));
        QCOMPARE(QSettings().value("defaultOffers/HEIC").toString(), "closed"); // Never offered again.
        // Declining a new one changes nothing either.
        click("formatPNGPane");
        QCOMPARE(viewer->requests.last(), "public.png");
        click("formatJPEGPane"); // Quiet while macOS asks.
        QCOMPARE(viewer->requests.last(), "public.png");
        viewer->finished();
        QVERIFY(!viewer->defaults().contains("PNG"));
        // Typing finds a format by its ending or its camera. One that is on goes back to Preview.
        const auto found = [&](const char *name) {
            auto *pane = visualItem(window->contentItem(), name);
            return pane && pane->hasActiveFocus();
        };
        type("can");
        QVERIFY(found("formatCR3Pane"));
        type("d"); // Nothing starts with "cand", so it starts again.
        QVERIFY(found("formatDNGPane"));
        QTest::keyClick(window, Qt::Key_Space); // Part of a name, not a choice.
        QVERIFY(!viewer->busy());
        QTest::keyClick(window, Qt::Key_Return);
        QCOMPARE(viewer->requests.last(), "Preview com.adobe.raw-image");
        capture("asking");
        viewer->finished();
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!panel->property("visible").toBool());

        // A photo of the same shape takes the landscape's place, and Preferences keeps its row.
        const auto place = landscape->mapRectToScene(landscape->boundingRect());
        const auto row = panel->property("row").toReal();
        open(QStringLiteral(SAMPLE_DIR "/IMG_2845.jpg"));
        QVERIFY(!landscape->isVisible());
        const auto *photo = window->findChild<QQuickItem *>("mainPhoto");
        const auto taken = photo->mapRectToScene(photo->boundingRect());
        QVERIFY(qAbs(place.x() - taken.x()) < 2 && qAbs(place.y() - taken.y()) < 2);
        QVERIFY(qAbs(place.width() - taken.width()) < 3 && qAbs(place.height() - taken.height()) < 2);
        const auto *film = window->findChild<QQuickItem *>("filmstrip");
        QCOMPARE(panel->property("row").toReal(), row);
        QVERIFY(qAbs(film->mapRectToScene(film->boundingRect()).center().y() - row) < 1);
    }

    void leadToFinder_data()
    {
        QTest::addColumn<QSize>("size");
        QTest::addColumn<QList<QRect>>("places");
        // Finder's window with the free area below, above, left and right of it.
        QTest::newRow("1440x900") << QSize(1440, 900)
            << QList<QRect>{{270, 100, 900, 440}, {460, 340, 900, 440}, {520, 50, 880, 730}, {40, 50, 880, 730}};
        QTest::newRow("1728x1117") << QSize(1728, 1117)
            << QList<QRect>{{400, 120, 920, 560}, {500, 430, 920, 560}, {640, 60, 1060, 940}};
        QTest::newRow("900x600") << QSize(900, 600)
            << QList<QRect>{{150, 50, 600, 260}, {200, 230, 600, 270}, {380, 40, 500, 460}};
    }

    void leadToFinder()
    {
        QFETCH(QSize, size);
        QFETCH(QList<QRect>, places);
        desktop.reset(); // It would fill the screen again.
        window->setGeometry({{30, 20}, size});
        QTRY_COMPARE(window->size(), size);
        const auto item = [&](const char *name) { return window->findChild<QQuickItem *>(name); };
        const auto text = [&](const char *name) { return item(name)->property("text").toString(); };
        // Where the letters are, not the whole room a text may fill.
        const auto painted = [&](const char *name) {
            return item(name)->mapRectToScene(item(name)->boundingRect());
        };
        const auto capture = [&](const QString &name) {
            if (!qEnvironmentVariableIsSet("SHOTVIEW_CAPTURE"))
                return;
            QTest::qWait(1100);
            QVERIFY(window->grabWindow().save(QString("finder-%1-%2.png").arg(QTest::currentDataTag(), name)));
        };
        for (const auto *name : {"finderWords", "finderOther", "finderCatcher", "dropFrame", "giantWords"})
            QVERIFY2(item(name), name);
        QTest::mouseMove(window, {5, 5});

        // Without a guide, as on Windows, the words are OR DROP ONE.
        QTRY_VERIFY(item("openPhoto")->isVisible());
        QVERIFY(item("dropLine")->isVisible());
        auto *empty = item("openPhoto")->parentItem();
        const auto area = [&] { return empty->property("area").toRectF(); };
        QVERIFY(!item("showMeHow")->isVisible());
        auto *guide = new FakeFinderGuide(window);
        window->setProperty("finderGuide", QVariant::fromValue<QObject *>(guide));
        QTRY_VERIFY(guide->watching());
        QCOMPARE(guide->viewer(), window->geometry());
        QVERIFY(!item("dropLine")->isVisible());
        QTRY_COMPARE(item("giantWords")->opacity(), 1);
        // It stands where a photo does, wherever the Dock is. A tall one covers its edge, but not SEE HOW.
        for (const QMargins margins : {QMargins(80, 32, 0, 0), QMargins(0, 32, 80, 0), QMargins(0, 24, 0, 220),
                                       QMargins(0, 24, 0, 4), QMargins(0, 32, 0, 90)}) {
            guide->margins = margins;
            guide->readReserved();
            const auto room = QRectF({}, size).marginsRemoved(margins);
            QTRY_COMPARE(QRectF(guide->room()), room);
            QCOMPARE(painted("openPhoto"), area());
            QVERIFY(qAbs(area().width() / area().height() - 1.5) < .01);
            QTRY_COMPARE(item("showMeHow")->opacity(), 1);
            QVERIFY(room.intersected(area()).contains(painted("showMeHow")));
        }
        const auto rest = painted("openPhoto");
        QCOMPARE(painted("giantWords").width(), rest.width()); // No strip beside the photo.
        capture("start");

        // New words rise from behind the rocks.
        auto *scene = item("giantWords")->parentItem();
        const auto words = scene->property("words");
        QCOMPARE(words.toStringList(), QStringList({"OPEN A", "PHOTO"}));
        scene->setProperty("words", QStringList({"DRAG", "ONE IN"}));
        QCOMPARE(scene->property("rise").toReal() > 0, !session->reducedMotion());
        QTRY_COMPARE(scene->property("rise").toReal(), 0);
        scene->setProperty("words", words);
        // High in the sky, the tops of the second rows are level, whatever their size.
        const auto sizes = scene->property("sizes");
        QSignalSpy paints(item("giantWords"), SIGNAL(painted()));
        const auto settle = [&] {
            do {
                paints.clear();
                QTest::qWait(150);
            } while (!paints.isEmpty());
        };
        settle();
        scene->setProperty("high", true);
        QTRY_VERIFY(!paints.isEmpty());
        settle();
        scene->setProperty("sizes", QVariant::fromValue(QList<double>{120, 140}));
        QTRY_VERIFY(!paints.isEmpty());
        QCOMPARE(scene->property("secondLine").toReal(), 265.8);
        scene->setProperty("sizes", sizes);
        scene->setProperty("high", false);
        QCOMPARE(scene->property("secondLine").toReal(), 468);

        QSignalSpy opens(item("openPhoto"), SIGNAL(clicked()));
        click("openPhoto");
        QCOMPARE(opens.count(), 1);
        QTRY_VERIFY(!guide->watching()); // The chooser is open.
        QVERIFY(QMetaObject::invokeMethod(window->findChild<QObject *>("openPhotoDialog"), "close"));
        QTRY_VERIFY(guide->watching());

        QMimeData data;
        data.setUrls({QUrl::fromLocalFile(QStringLiteral(SAMPLE_DIR "/IMG_2846.jpg"))});
        const auto hold = [&](const QMimeData &photo) {
            QDragEnterEvent enter(QPoint(30, 300), Qt::CopyAction, &photo, Qt::LeftButton, Qt::NoModifier);
            QCoreApplication::sendEvent(window, &enter);
        };
        const auto leave = [&] {
            QDragLeaveEvent leave;
            QCoreApplication::sendEvent(window, &leave);
        };

        // The words stand clear of Finder's window, the menu bar and the Dock, wherever it is.
        const char *names[] = {"below", "above", "left", "right"};
        for (int i = 0; i < places.size(); ++i) {
            const auto finder = places[i];
            guide->windows = {finder.translated(window->position())};
            guide->finderInFront(true);
            if (i == 0 && !session->reducedMotion())
                QVERIFY(item("finderWords")->parentItem()->opacity() < 1); // They fade in.
            QTRY_COMPARE(guide->area(), FinderGuide::freeArea({{}, size}, {0, 32, 0, 90}, {finder}));
            QTRY_VERIFY(item("finderWords")->isVisible());
            QCOMPARE(text("finderWords"), "DRAG YOUR PHOTO HERE");
            // In a narrow place it takes two rows.
            QTRY_COMPARE(text("finderOther").replace('\n', ' '), "OR RIGHT-CLICK › OPEN WITH › SHOTVIEW");
            QCOMPARE(text("finderOther").contains('\n'), guide->area().width() < 380);
            // The raised style adds a pixel around the letters.
            const auto free = QRectF(guide->area()).adjusted(-1, -1, 1, 1);
            const auto both = [&] { return painted("finderWords").united(painted("finderOther")); };
            QTRY_VERIFY(free.contains(both()));
            QVERIFY(qAbs(both().center().x() - free.center().x()) < 1);
            QVERIFY(qAbs(both().center().y() - free.center().y()) < 20);
            QVERIFY(painted("finderOther").top() > painted("finderWords").bottom() - 2);
            QTRY_COMPARE(item("finderWords")->parentItem()->opacity(), 1);
            // The landscape fills the screen.
            QTRY_COMPARE(item("openPhoto")->size(), QSizeF(window->size()));
            QTRY_COMPARE(item("giantWords")->opacity(), 0);
            capture(names[i]);
            hold(data);
            QTRY_COMPARE(text("finderWords"), "DROP TO OPEN");
            QVERIFY(!item("finderOther")->isVisible() && item("dropFrame")->isVisible());
            QTRY_VERIFY(free.contains(painted("finderWords")));
            capture(QString("held-") + names[i]);
            leave();
            QTRY_VERIFY(!item("dropFrame")->isVisible());
        }

        // No room: no words. A held photo still shows where it can go.
        guide->windows = {QRect({10, 34}, size - QSize(20, 130)).translated(window->position())};
        QTRY_VERIFY(!item("finderWords")->isVisible());
        QVERIFY(!item("finderOther")->isVisible());
        hold(data);
        QTRY_VERIFY(item("dropFrame")->isVisible());
        QVERIFY(!item("finderWords")->isVisible());
        capture("held-no-room");
        leave();

        // A click comes back. It opens nothing and closes nothing, even where the × was.
        QSignalSpy closed(session.get(), &ViewerSession::closeRequested);
        opens.clear();
        auto *close = item("closeButton");
        QTRY_VERIFY(!close->isVisible());
        for (const auto &point : {QPoint(40, size.height() - 40), QPoint(size.width() / 2, size.height() / 2),
                                  close->mapToScene(close->boundingRect().center()).toPoint()})
            QTest::mouseClick(window, Qt::LeftButton, {}, point);
        QCOMPARE(opens.count(), 0);
        QVERIFY(!window->property("modalOpen").toBool());
        QCOMPARE(closed.count(), 0);
        guide->finderInFront(false);
        QTRY_VERIFY(!item("finderCatcher")->isVisible());
        QTRY_COMPARE(painted("openPhoto"), rest);
        QTRY_COMPARE(item("giantWords")->opacity(), 1);
        capture("start-again");

        // Preferences or a photo: no guide.
        QVERIFY(QMetaObject::invokeMethod(window, "showSettings"));
        QTRY_VERIFY(!guide->watching());
        QTRY_COMPARE(painted("openPhoto"), area()); // Preferences puts its page there.
        capture("preferences");
        QVERIFY(QMetaObject::invokeMethod(window->findChild<QObject *>("settings"), "close"));
        QTRY_VERIFY(guide->watching());
        QTRY_COMPARE(painted("openPhoto"), rest);

        // Only a photo file opens.
        const auto drop = [&](const QMimeData &photo) {
            hold(photo);
            if (QGuiApplication::platformName() == "offscreen")
                QTest::ignoreMessage(QtWarningMsg, "This plugin does not support raise()");
            QDropEvent event(QPointF(30, 300), Qt::CopyAction, &photo, Qt::LeftButton, Qt::NoModifier);
            QCoreApplication::sendEvent(window, &event);
        };
        QMimeData link;
        link.setUrls({QUrl("https://example.invalid/photo.jpg")});
        drop(link);
        QCOMPARE(session->error(), "That isn’t a photo file");
        QVERIFY(guide->watching());
        // ShotView comes to the front with the photo, or Finder would cover it.
        QWindow finder;
        finder.show();
        finder.requestActivate();
        QTRY_VERIFY(!window->isActive());
        drop(data);
        QTRY_VERIFY(window->isActive());
        QTRY_VERIFY(!session->path().isEmpty());
        QTRY_VERIFY(!guide->watching());
    }

    void tour()
    {
        desktop.reset(); // It would fill the screen again.
        const QSize screen(1440, 900);
        window->setGeometry({{30, 20}, screen});
        QTRY_COMPARE(window->size(), screen);
        const auto shown = [&](const char *name) { return visualItem(window->contentItem(), name); };
        const auto text = [&](const char *name) {
            auto *item = shown(name);
            return item ? item->property("text").toString() : QString();
        };
        const auto place = [&](const char *name) {
            auto *item = shown(name);
            return item ? item->mapRectToScene(item->boundingRect()) : QRectF();
        };
        const auto capture = [&](const QString &name) {
            if (!qEnvironmentVariableIsSet("SHOTVIEW_CAPTURE"))
                return;
            QTest::qWait(1100);
            QVERIFY(window->grabWindow().save(QString("tour-%1.png").arg(name)));
        };

        // Without a guide, as on Windows, there is no tour.
        QTRY_VERIFY(shown("openPhoto"));
        QTRY_VERIFY(shown("dropLine"));
        auto *empty = shown("openPhoto")->parentItem();
        const auto lesson = [&] { return empty->property("lesson").toInt(); };
        const auto words = [&] {
            return shown("giantWords")->parentItem()->property("words").toStringList().join(' ');
        };
        QTRY_COMPARE(shown("giantWords")->opacity(), 1);
        QVERIFY(QMetaObject::invokeMethod(empty, "startTour"));
        QTest::keyClick(window, Qt::Key_Right);
        QCOMPARE(lesson(), 0);
        QVERIFY(!shown("tourBar"));

        // The strip's pictures load only for the strip, and before it shows.
        auto *frame = window->findChild<QQuickItem *>("tourFrame");
        QList<QQuickItem *> pictures;
        for (auto *light : frame->childItems()) {
            if (light->objectName() == "tourLight")
                pictures += light->childItems().constFirst();
        }
        QCOMPARE(pictures.size(), 7);
        for (auto *photo : window->findChild<QQuickItem *>("tourFilm")->childItems()) {
            if (photo->objectName() == "tourPhoto")
                pictures += photo;
        }
        QCOMPARE(pictures.size(), 14);
        const auto withSource = [&] {
            return std::ranges::count_if(pictures, [](auto *picture) {
                return !picture->property("source").toUrl().isEmpty();
            });
        };
        QCOMPARE(withSource(), 0);
        QList<qsizetype> readyAtShow;
        auto *strip = frame->parentItem();
        connect(strip, &QQuickItem::enabledChanged, strip, [&, strip] {
            if (strip->isEnabled())
                readyAtShow += std::ranges::count_if(pictures, [](auto *picture) {
                    return picture->property("status").toInt() == 1; // Image.Ready
                });
        });
        const auto unwatch = qScopeGuard([&] { strip->disconnect(strip); });

        auto *guide = new FakeFinderGuide(window);
        window->setProperty("finderGuide", QVariant::fromValue<QObject *>(guide));
        QTRY_VERIFY(guide->watching());
        // The Dock has the filmstrip's place until the tour starts. The photo doesn't move.
        QTRY_COMPARE(shown("showMeHow") ? shown("showMeHow")->opacity() : 0, 1);
        QCOMPARE(text("showMeHow"), "SEE HOW");
        QVERIFY(!shown("dropLine"));
        for (const auto *name : {"tourBar", "tourFilm", "filmstrip"})
            QVERIFY2(!shown(name), name);
        QTest::keyClick(window, Qt::Key_Right);
        QCOMPARE(lesson(), 0);
        QVERIFY(!session->touring());
        capture("start");
        QTRY_COMPARE(withSource(), 14);
        QTRY_COMPARE(std::ranges::count_if(pictures, [](auto *picture) {
            return picture->property("status").toInt() == 1; // Image.Ready
        }), 14);

        const auto atStart = place("openPhoto");
        click("showMeHow");
        QCOMPARE(readyAtShow, QList<qsizetype>{14});
        QTRY_COMPARE(strip->opacity(), 1);
        QTRY_VERIFY(!shown("showMeHow"));
        QCOMPARE(place("openPhoto"), atStart);
        QCOMPARE(lesson(), 1);
        QVERIFY(session->touring());
        QCOMPARE(words(), "DRAG ONE IN");
        QCOMPARE(text("tourStep"), "1 OF 6");
        QCOMPARE(text("tourBar"), "NEXT");
        QVERIFY(shown("tourClose"));

        const auto pause = [] { QTest::qWait(QGuiApplication::styleHints()->mouseDoubleClickInterval() + 50); };
        // NEXT, the arrow and the key each go one on.
        const QStringList all{"DRAG ONE IN", "OR RIGHT-CLICK", "FROM THE MENU",
                              "USE THE ARROWS", "DOUBLE-CLICK TO ZOOM", "MAKE IT DEFAULT"};
        // The filmstrip holds the tour's photos only. The one behind the bar is the large one and lights the bar.
        const auto photo = [&](int at) {
            const auto number = [](QQuickItem *item, const char *property) {
                return item->property(property).toUrl().fileName().section('-', -1);
            };
            const auto top = [&](QQuickItem *parent, const char *name) {
                QQuickItem *last = nullptr;
                for (auto *item : parent->childItems()) {
                    if (item->objectName() == name && item->opacity() == 1 && item->isVisible())
                        last = item;
                }
                return last;
            };
            auto *film = shown("tourFilm");
            QTRY_COMPARE(film->property("current").toReal(), at);
            QList<QQuickItem *> photos;
            for (auto *item : film->childItems()) {
                if (item->objectName() == "tourPhoto")
                    photos += item;
            }
            QCOMPARE(photos.size(), 7);
            const auto bar = place("tourFrame");
            for (int i = 0; i < photos.size(); ++i) {
                const auto x = photos[i]->mapRectToScene(photos[i]->boundingRect()).center().x();
                QVERIFY(i < at ? x < bar.left() : i > at ? x > bar.right() : bar.contains(QPointF(x, bar.center().y())));
            }
            const auto name = number(photos[at], "source");
            QTRY_COMPARE(number(top(frame, "tourLight"), "photo"), name);
            auto *scene = shown("giantWords")->parentItem();
            QTRY_COMPARE(top(scene, "scenePhoto")->property("status").toInt(), 1); // Image.Ready
            QTRY_COMPARE(number(top(scene, "scenePhoto"), "source"), at ? name : "open.jpg");
        };
        for (int i = 1; i <= 6; ++i) {
            QCOMPARE(lesson(), i);
            photo(i);
            QCOMPARE(words(), all[i - 1]);
            QCOMPARE(text("tourStep"), QString("%1 OF 6").arg(i));
            QCOMPARE(text("tourBar"), i < 6 ? "NEXT" : "DONE");
            QCOMPARE(shown("tourNext")->isEnabled(), i < 6);
            QVERIFY(shown("tourPrevious")->isEnabled());
            capture(QString("lesson-%1").arg(i));
            if (i == 6)
                pause(); // DONE comes where NEXT was.
            if (i % 3 == 0)
                QTest::keyClick(window, Qt::Key_Right);
            else
                click(i % 3 == 1 ? "tourBar" : "tourNext");
        }
        QCOMPARE(lesson(), 6); // The key goes no further.
        click("tourPrevious");
        QCOMPARE(lesson(), 5);
        QTest::keyClick(window, Qt::Key_Left);
        QCOMPARE(lesson(), 4);
        const auto go = [&](int to) {
            QVERIFY(QMetaObject::invokeMethod(empty, "go", Q_ARG(int, to)));
            if (to)
                QTRY_COMPARE(strip->opacity(), 1); // It comes in with the tour.
        };
        go(6);
        click("tourBar"); // DONE
        QCOMPARE(lesson(), 0);
        QVERIFY(!session->touring());
        QCOMPARE(words(), "OPEN A PHOTO");
        QCOMPARE(place("openPhoto"), atStart);
        QTRY_VERIFY(!shown("tourBar") && shown("showMeHow"));
        for (const bool key : {false, true}) {
            pause();
            go(1);
            if (key)
                QTest::keyClick(window, Qt::Key_Left);
            else
                click("tourPrevious");
            QCOMPARE(lesson(), 0);
            QVERIFY(!session->touring());
        }

        // The second click of a double-click never undoes or outdoes the first, also where the strip was.
        QSignalSpy closed(session.get(), &ViewerSession::closeRequested);
        QSignalSpy opens(empty, SIGNAL(openRequested()));
        const auto twice = [&](const char *name) {
            pause();
            QTest::mouseDClick(window, Qt::LeftButton, {}, place(name).center().toPoint());
            QCOMPARE(lesson(), 0);
            QVERIFY(!session->touring());
            QCOMPARE(closed.count(), 0);
            QCOMPARE(opens.count(), 0);
        };
        go(6);
        twice("tourBar"); // DONE
        go(5);
        pause();
        QTest::mouseDClick(window, Qt::LeftButton, {}, place("tourBar").center().toPoint()); // NEXT
        QCOMPARE(lesson(), 6);
        pause();
        click("tourBar");
        QCOMPARE(lesson(), 0);
        go(1);
        twice("tourClose");
        pause();
        QTest::mouseDClick(window, Qt::LeftButton, {}, place("showMeHow").center().toPoint());
        QCOMPARE(lesson(), 1);
        QCOMPARE(opens.count(), 0);
        pause();

        // Space on the bar goes all the way and keeps the keyboard, also as the button changes its words.
        const auto focus = [&](const char *name) { shown(name)->forceActiveFocus(Qt::TabFocusReason); };
        const auto focused = [&] {
            return window->activeFocusItem() ? window->activeFocusItem()->objectName() : QString();
        };
        focus("tourBar");
        for (int i = 2; i <= 6; ++i) {
            QTest::keyClick(window, Qt::Key_Space);
            QCOMPARE(lesson(), i);
            QCOMPARE(focused(), "tourBar");
        }
        pause();
        QTest::keyClick(window, Qt::Key_Space);
        QCOMPARE(lesson(), 0);
        // The keys still reach the viewer, also after the keyboard started the tour.
        pause();
        QTRY_VERIFY(shown("showMeHow"));
        focus("showMeHow");
        QTest::keyClick(window, Qt::Key_Space);
        QCOMPARE(lesson(), 1);
        QTest::keyClick(window, Qt::Key_Right);
        QCOMPARE(lesson(), 2);
        // An arrow that has nowhere to go hands the keyboard back.
        for (const auto key : {Qt::Key_Space, Qt::Key_Right}) {
            go(5);
            focus("tourNext");
            QTest::keyClick(window, key);
            QCOMPARE(lesson(), 6);
            QTest::keyClick(window, Qt::Key_Left);
            QCOMPARE(lesson(), 5);
        }
        // Tab goes from left to right.
        focus("tourPrevious");
        for (const auto *name : {"tourBar", "tourClose", "tourNext"}) {
            QTest::keyClick(window, Qt::Key_Tab);
            QCOMPARE(focused(), name);
        }

        // Esc and a click on or beside the landscape go back to the start. A click between the thumbnails does nothing.
        go(2);
        QTest::mouseClick(window, Qt::LeftButton, {}, (place("tourPrevious").center() + QPointF(60, 0)).toPoint());
        QCOMPARE(lesson(), 2);
        QTest::keyClick(window, Qt::Key_Escape);
        QCOMPARE(lesson(), 0);
        QCOMPARE(closed.count(), 0);
        pause();
        go(2);
        click("openPhoto");
        QCOMPARE(lesson(), 0);
        QCOMPARE(opens.count(), 0);
        // A double-click does no more than that. A later click works as always.
        const QPoint beside(40, screen.height() / 2);
        for (const auto &point : {beside, place("openPhoto").center().toPoint()}) {
            pause();
            go(2);
            QTest::mouseDClick(window, Qt::LeftButton, {}, point);
            QCOMPARE(lesson(), 0);
            QVERIFY(!session->touring());
            QCOMPARE(closed.count(), 0);
            QCOMPARE(opens.count(), 0);
            QVERIFY(!window->property("modalOpen").toBool());
        }
        pause();
        QTest::mouseClick(window, Qt::LeftButton, {}, beside); // Nothing is there to click.
        QCOMPARE(closed.count(), 0);
        QTest::keyClick(window, Qt::Key_Escape);
        QCOMPARE(closed.count(), 1);
        click("openPhoto");
        QCOMPARE(opens.count(), 1);
        QVERIFY(QMetaObject::invokeMethod(window->findChild<QObject *>("openPhotoDialog"), "close"));
        QTRY_VERIFY(guide->watching());
        window->requestActivate(); // The test's own dialog doesn't give it back.
        QTRY_VERIFY(window->activeFocusItem());

        // The real Finder ends it.
        go(2);
        shown("tourBar")->forceActiveFocus(Qt::TabFocusReason);
        guide->finderInFront(true);
        QTRY_VERIFY(shown("finderWords"));
        QCOMPARE(lesson(), 0);
        QVERIFY(!session->touring());
        // The strip fades out as it was.
        auto *bar = window->findChild<QQuickItem *>("tourBar");
        QCOMPARE(bar->property("text").toString(), "NEXT");
        QCOMPARE(bar->opacity(), 1);
        QTRY_VERIFY(!shown("tourBar"));
        QCOMPARE(bar->property("text").toString(), "NEXT");
        guide->finderInFront(false);
        QTRY_VERIFY(shown("showMeHow"));
        QVERIFY(!shown("tourBar"));

        // Preferences only covers it, and the keys work again afterwards.
        go(2);
        shown("tourBar")->forceActiveFocus(Qt::TabFocusReason);
        auto *settings = window->findChild<QObject *>("settings");
        QVERIFY(QMetaObject::invokeMethod(window, "showSettings"));
        QTRY_VERIFY(!shown("tourBar"));
        QTRY_COMPARE(shown("giantWords") ? shown("giantWords")->opacity() : 0, 0);
        QCOMPARE(lesson(), 2);
        QVERIFY(session->touring());
        QTRY_VERIFY(settings->property("opened").toBool());
        QVERIFY(QMetaObject::invokeMethod(settings, "close"));
        QTRY_COMPARE(text("tourStep"), "2 OF 6");
        QTRY_VERIFY(!settings->property("visible").toBool());
        QTest::keyClick(window, Qt::Key_Right);
        QCOMPARE(lesson(), 3);

        // × ends it too. The Help menu starts it as well.
        shown("tourClose")->forceActiveFocus(Qt::TabFocusReason);
        QTest::keyClick(window, Qt::Key_Space);
        QCOMPARE(lesson(), 0);
        QVERIFY(!session->touring());
        QCOMPARE(window->findChild<QQuickItem *>("tourStep")->property("text").toString(), "3 OF 6");
        for (const auto *name : {"tourBar", "tourClose", "tourPrevious", "tourNext", "tourPhoto"})
            QTRY_VERIFY2(!shown(name), name);
        QTest::keyClick(window, Qt::Key_Right);
        QCOMPARE(lesson(), 0);
        QTest::keyClick(window, Qt::Key_Escape); // The keys still reach the viewer.
        QCOMPARE(closed.count(), 2);
        QObject *menu = nullptr;
        for (auto *action : window->findChildren<QObject *>()) {
            if (action->inherits("QQuickAction") && action->property("text") == "Drag a Photo In")
                menu = action;
        }
        QVERIFY(menu && menu->property("enabled").toBool());
        QVERIFY(QMetaObject::invokeMethod(menu, "trigger"));
        QCOMPARE(lesson(), 1);
        QTRY_COMPARE(text("tourStep"), "1 OF 6");

        // Everything stays in the window, in a photo's own place. The thumbnails go first, then the bar shrinks.
        struct Fit {
            QSize size;
            QMargins margins;
            int photos;
        };
        for (const auto &[size, margins, photos] :
             {Fit{{1440, 900}, {0, 32, 0, 90}, 6}, Fit{{900, 600}, {0, 32, 0, 90}, 4},
              Fit{{700, 900}, {0, 32, 0, 90}, 2}, Fit{{440, 340}, {0, 32, 0, 90}, 0},
              Fit{{440, 340}, {80, 32, 0, 0}, 0}}) {
            window->setGeometry({{30, 20}, size});
            QTRY_COMPARE(window->size(), size);
            guide->margins = margins;
            guide->readReserved();
            const QRectF room({}, size); // The Dock is hidden.
            QTRY_COMPARE(QRectF(guide->room()), room.marginsRemoved(margins));
            QTRY_COMPARE(place("openPhoto"), empty->property("area").toRectF());
            QTRY_COMPARE(place("tourFrame").center().y(), empty->property("row").toReal());
            QVERIFY(room.contains(place("openPhoto")));
            const auto frame = place("tourFrame");
            QCOMPARE(frame.width(), qMin(384., room.width() - 48));
            QCOMPARE(frame.height(), 32);
            QVERIFY(qAbs(frame.center().x() - room.center().x()) <= 1);
            QVERIFY(frame.top() > place("openPhoto").bottom());
            for (const auto *name : {"tourPrevious", "tourNext"}) {
                QVERIFY2(room.contains(place(name)), name);
                QVERIFY2(!place(name).intersects(frame), name);
            }
            const auto film = place("tourFilm");
            const auto seen = [&] {
                int count = 0;
                for (auto *photo : shown("tourFilm")->childItems()) {
                    const auto at = photo->mapRectToScene(photo->boundingRect());
                    count += photo->objectName() == "tourPhoto" && film.contains(at) && !at.intersects(frame);
                }
                return count;
            };
            QTRY_COMPARE(seen(), photos);
            capture(QString("%1x%2-%3").arg(size.width()).arg(size.height()).arg(margins.left()));
        }
        window->setGeometry({{30, 20}, screen});
        guide->margins = {0, 32, 0, 90};
        guide->readReserved();

        // A Dock that changed while the tour hid it is read when the tour ends.
        go(0);
        QTest::qWait(50); // It is read after this turn.
        guide->hidden = true;
        guide->margins = {80, 32, 0, 0};
        go(2);
        QTest::qWait(50);
        QCOMPARE(QRectF(guide->room()), QRectF({}, screen).marginsRemoved({0, 32, 0, 90}));
        guide->hidden = false;
        go(0);
        QTRY_COMPARE(QRectF(guide->room()), QRectF({}, screen).marginsRemoved({80, 32, 0, 0}));
        guide->margins = {0, 32, 0, 90};
        guide->readReserved();

        // What isn't a photo leaves the tour alone. Its message doesn't cover the strip.
        go(2);
        QFile notes(dir.filePath("notes.txt"));
        QVERIFY(notes.open(QIODevice::WriteOnly));
        session->openUrl(QUrl::fromLocalFile(notes.fileName()));
        QTRY_VERIFY(shown("toast"));
        QCOMPARE(lesson(), 2);
        QVERIFY(session->touring());
        QTRY_VERIFY(!place("toast").intersects(place("tourFrame")));
        capture("message");
        session->clearError();

        // Without its start screen, there is no tour, or the Dock would stay hidden.
        focus("tourBar");
        closed.clear();
        session->toggleFavorites();
        QTRY_VERIFY(!shown("openPhoto"));
        QVERIFY(!session->touring());
        QTest::keyClick(window, Qt::Key_Escape); // The keys still reach the viewer.
        QCOMPARE(closed.count(), 1);
        session->toggleFavorites();
        QTRY_VERIFY(shown("openPhoto"));
        QCOMPARE(lesson(), 0);

        go(2);
        QTRY_COMPARE(place("openPhoto"), empty->property("area").toRectF());
        const auto toured = place("openPhoto");
        const auto touredRow = place("tourFrame").center().y();
        open(QStringLiteral(SAMPLE_DIR "/IMG_2846.jpg"));
        QCOMPARE(lesson(), 0);
        // A photo of the same shape and its filmstrip stand where the tour's did.
        QTRY_VERIFY(shown("filmstrip"));
        QCOMPARE(place("filmstrip").center().y(), touredRow);
        const auto *large = window->findChild<QQuickItem *>("mainPhoto");
        const auto opened = large->mapRectToScene(large->boundingRect());
        QVERIFY2((opened.center() - toured.center()).manhattanLength() < 2 && qAbs(opened.width() - toured.width()) < 3,
                 qPrintable(QString("%1 %2 %3").arg(opened.x()).arg(opened.y()).arg(opened.width())));
        QVERIFY(!shown("tourBar") && !shown("openPhoto"));
        QCOMPARE(withSource(), 0);
        QVERIFY(QMetaObject::invokeMethod(empty, "startTour"));
        QCOMPARE(lesson(), 0);
        QVERIFY(!session->touring());
    }

    // Help opens a lesson over a photo, which comes back as it was.
    void lessonOverPhoto()
    {
        desktop.reset(); // It would fill the screen again.
        window->setGeometry({{30, 20}, QSize(1440, 900)});
        auto *guide = new FakeFinderGuide(window);
        window->setProperty("finderGuide", QVariant::fromValue<QObject *>(guide));
        const auto shown = [&](const char *name) { return visualItem(window->contentItem(), name); };
        QTRY_VERIFY(shown("showMeHow"));
        auto *empty = shown("openPhoto")->parentItem();
        const auto lesson = [&] { return empty->property("lesson").toInt(); };
        const auto help = [&](const char *name) {
            for (auto *action : window->findChildren<QObject *>()) {
                if (action->inherits("QQuickAction") && action->property("text") == QString::fromUtf8(name))
                    return action;
            }
            return static_cast<QObject *>(nullptr);
        };
        const char *names[] = {"Drag a Photo In", "Right-Click in Finder", "Open from the Menu",
                               "Use the Arrows", "Double-Click to Zoom", "Make It Default"};
        const auto start = [&](int number) {
            auto *action = help(names[number - 1]);
            QVERIFY(action);
            QTRY_VERIFY(action->property("enabled").toBool());
            QVERIFY(QMetaObject::invokeMethod(action, "trigger"));
            QCOMPARE(lesson(), number);
            QVERIFY(session->touring());
            QTRY_VERIFY(shown("tourBar"));
        };
        // Each has its line, also without a photo.
        for (int i = 1; i <= 6; ++i)
            start(i);
        QTest::keyClick(window, Qt::Key_Escape);
        QCOMPARE(lesson(), 0);
        QTRY_VERIFY(shown("showMeHow"));
        QVERIFY(!session->photoOpened());

        QTemporaryDir folder;
        for (const auto *name : {"a.jpg", "b.jpg", "c.jpg"})
            QVERIFY(QFile::copy(QStringLiteral(SAMPLE_DIR "/IMG_2846.jpg"), folder.filePath(name)));
        open(folder.filePath("b.jpg"));
        QTRY_COMPARE(session->count(), 3);
        QVERIFY(session->photoOpened());
        const auto path = session->path();
        auto *photo = window->findChild<QQuickItem *>("mainPhoto");
        const auto back = [&] {
            QCOMPARE(lesson(), 0);
            QVERIFY(!session->touring());
            QCOMPARE(session->path(), path);
            QTRY_VERIFY(photo->isVisible());
            QVERIFY(!shown("openPhoto") && !shown("lesson") && !shown("tourBar"));
        };

        QTest::keyClick(window, Qt::Key_1);
        QTRY_COMPARE(window->property("zoomed").toBool(), true);
        QTRY_VERIFY(!session->busy()); // All of it is read.
        QTest::qWait(500);
        const auto zoomed = QRectF(photo->position(), photo->size());
        QSignalSpy closed(session.get(), &ViewerSession::closeRequested);
        start(5);
        QVERIFY(!photo->isVisible());
        for (const auto *name : {"filmstrip", "favoriteButton", "slideshowButton", "shareButton", "lastPhoto"})
            QTRY_VERIFY2(!shown(name), name);
        // The photo's keys do nothing. The arrows step through the lessons.
        for (const auto key : {Qt::Key_Delete, Qt::Key_Backspace, Qt::Key_R, Qt::Key_H, Qt::Key_Space, Qt::Key_G,
                               Qt::Key_I, Qt::Key_0, Qt::Key_Plus, Qt::Key_F, Qt::Key_E, Qt::Key_Return})
            QTest::keyClick(window, key);
        for (const auto *name : {"Move to Trash…", "Rotate Right", "Grid View", "Zoom In", "Copy Photo", "Next Photo"})
            QVERIFY2(!help(name)->property("enabled").toBool(), name);
        QVERIFY(!window->property("modalOpen").toBool() && !window->property("grid").toBool());
        QVERIFY(!window->property("info").toBool() && !session->playing() && !session->favorite());
        QCOMPARE(session->rotation(), 0);
        QTest::keyClick(window, Qt::Key_Left);
        QCOMPARE(lesson(), 4);
        QCOMPARE(session->path(), path);
        if (qEnvironmentVariableIsSet("SHOTVIEW_CAPTURE")) {
            QTest::qWait(1500);
            QVERIFY(window->grabWindow().save("over-photo.png"));
        }
        QTest::keyClick(window, Qt::Key_Escape);
        back();
        QCOMPARE(closed.count(), 0);
        QCOMPARE(QRectF(photo->position(), photo->size()), zoomed);

        // Every other way out. The second click of a double-click doesn't reach the photo.
        const auto pause = [] { QTest::qWait(QGuiApplication::styleHints()->mouseDoubleClickInterval() + 50); };
        for (const QPoint &point : {QPoint(720, 300), QPoint(40, 450)}) {
            start(1);
            pause();
            QTest::mouseDClick(window, Qt::LeftButton, {}, point);
            back();
            QCOMPARE(closed.count(), 0);
            QCOMPARE(QRectF(photo->position(), photo->size()), zoomed);
        }
        for (const auto *name : {"tourClose", "tourPrevious"}) {
            start(1);
            pause();
            click(name);
            back();
        }
        start(6);
        pause();
        click("tourBar"); // DONE
        back();
        start(1);
        guide->finderInFront(true); // It leads to Finder only without a photo.
        QVERIFY(!guide->guiding() && lesson() == 1);
        guide->finderInFront(false);
        QTest::keyClick(window, Qt::Key_Escape);
        back();

        // The grid and the details come back too, and a slideshow stops.
        QVERIFY(QMetaObject::invokeMethod(window, "switchGrid"));
        start(2);
        QTest::keyClick(window, Qt::Key_Return);
        QTest::keyClick(window, Qt::Key_Escape);
        QCOMPARE(lesson(), 0);
        QVERIFY(window->property("grid").toBool() && !photo->isVisible());
        QVERIFY(QMetaObject::invokeMethod(window, "switchGrid"));
        QTest::keyClick(window, Qt::Key_I);
        QTRY_VERIFY(shown("photoInfo"));
        start(2);
        QTRY_VERIFY(!shown("photoInfo"));
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(shown("photoInfo"));
        QTest::keyClick(window, Qt::Key_I);
        QTest::keyClick(window, Qt::Key_Space);
        QVERIFY(session->playing());
        start(3);
        QVERIFY(!session->playing());

        // Another photo ends the lesson, and so does the same one.
        open(folder.filePath("c.jpg"));
        QCOMPARE(lesson(), 0);
        QVERIFY(!session->touring());
        start(3);
        open(folder.filePath("c.jpg"));
        QCOMPARE(lesson(), 0);

        // The start screen no longer offers what Help has.
        ViewerSession later;
        QVERIFY(later.photoOpened());
        QQmlApplicationEngine other;
        auto *next = loadViewer(other, later);
        QVERIFY(next);
        next->setProperty("finderGuide", QVariant::fromValue<QObject *>(new FakeFinderGuide(next)));
        next->show();
        QTRY_VERIFY(visualItem(next->contentItem(), "giantWords"));
        QTRY_COMPARE(visualItem(next->contentItem(), "giantWords")->property("shown").toBool(), true);
        QTest::qWait(400);
        QVERIFY(!visualItem(next->contentItem(), "showMeHow"));
    }

    // The drawn lessons, each moment set by hand.
    void lessons()
    {
        desktop.reset(); // It would fill the screen again.
        window->setGeometry({{30, 20}, QSize(1440, 900)});
        auto *guide = new FakeFinderGuide(window);
        window->setProperty("finderGuide", QVariant::fromValue<QObject *>(guide));
        const auto shown = [&](const char *name) { return visualItem(window->contentItem(), name); };
        const auto place = [&](const char *name) {
            auto *item = shown(name);
            return item ? item->mapRectToScene(item->boundingRect()) : QRectF();
        };
        const auto tip = [&] { return shown("lessonPointer")->mapToScene({0, 0}); };
        QTRY_VERIFY(shown("showMeHow"));
        auto *empty = shown("openPhoto")->parentItem();
        const auto stand = [&] { return empty->property("area").toRectF(); };
        const auto go = [&](int to) {
            QMetaObject::invokeMethod(empty, "go", Q_ARG(int, to));
            QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete); // the lesson before
            if (to)
                QTRY_VERIFY(shown("tourFrame")); // It comes in with the tour.
        };
        const auto on = [&] { return empty->findChildren<QQuickItem *>("lesson"); };
        const auto at = [&](qreal time) {
            on().constFirst()->setProperty("animate", true); // Else the last lesson never asks.
            on().constFirst()->setProperty("paused", true);
            on().constFirst()->setProperty("time", time);
        };
        const auto capture = [&](const QString &name) {
            if (qEnvironmentVariableIsSet("SHOTVIEW_CAPTURE"))
                QVERIFY(window->grabWindow().save(QString("lesson-%1.png").arg(name)));
        };
        const auto parts = [](QQuickItem *root) {
            QList<QQuickItem *> all{root};
            for (int i = 0; i < all.size(); ++i)
                all += all[i]->childItems();
            return all;
        };
        QVERIFY(on().isEmpty());

        // Only the current lesson exists. Its clock runs, and stands still without animation.
        const QList<qreal> still{.47, .52, .28, .45, .6, .55};
        for (int i = 1; i <= 6; ++i) {
            go(i);
            QCOMPARE(on().size(), 1);
            auto *lesson = on().constFirst();
            if (!session->reducedMotion()) {
                const auto before = lesson->property("time").toReal();
                QTRY_VERIFY(lesson->property("time").toReal() != before);
            }
            lesson->setProperty("animate", false);
            QTest::qWait(50);
            QCOMPARE(lesson->property("time").toReal(), still[i - 1]);
        }

        // Shown again, a lesson starts over.
        if (!session->reducedMotion()) {
            go(1);
            at(.9);
            go(2);
            go(1);
            QCOMPARE(on().constFirst()->property("time").toReal(), 0); // The clock can't tick before events run.
            QTRY_VERIFY(on().constFirst()->property("time").toReal() > 0);
        }

        // It waits behind Preferences, behind other apps and while a photo is held over it.
        if (!session->reducedMotion()) {
            go(1);
            QCOMPARE(on().size(), 1);
            auto *lesson = on().constFirst();
            const auto time = [&] { return lesson->property("time").toReal(); };
            const auto waits = [&] {
                const auto before = time();
                QTest::qWait(80);
                return time() == before;
            };
            QTRY_VERIFY(!waits());
            auto *settings = window->findChild<QObject *>("settings");
            QVERIFY(QMetaObject::invokeMethod(window, "showSettings"));
            QTRY_VERIFY(!shown("lesson"));
            QVERIFY(waits());
            const auto left = time();
            QTRY_VERIFY(settings->property("opened").toBool());
            QVERIFY(QMetaObject::invokeMethod(settings, "close"));
            QTRY_VERIFY(!waits());
            QCOMPARE(on().constFirst(), lesson);
            QVERIFY(time() > left);
            // Behind a panel that leaves the landscape on show too.
            auto *chooser = window->findChild<QObject *>("openPhotoDialog");
            QVERIFY(QMetaObject::invokeMethod(window, "openPhoto"));
            QTRY_VERIFY(chooser->property("visible").toBool());
            QVERIFY(shown("lesson") && window->isActive());
            QVERIFY(waits());
            QVERIFY(QMetaObject::invokeMethod(chooser, "close"));
            window->requestActivate(); // The test's own dialog doesn't give it back.
            QTRY_VERIFY(!waits());
            {
                QWindow other;
                other.show();
                other.requestActivate();
                QTRY_VERIFY(!window->isActive());
                QVERIFY(waits());
            }
            window->requestActivate();
            QTRY_VERIFY(!waits());
            QMimeData photo;
            photo.setUrls({QUrl::fromLocalFile(QStringLiteral(SAMPLE_DIR "/IMG_2846.jpg"))});
            QDragEnterEvent enter(QPointF(720, 300), Qt::CopyAction, &photo, Qt::LeftButton, Qt::NoModifier);
            QCoreApplication::sendEvent(window, &enter);
            QTRY_VERIFY(!shown("lesson"));
            QVERIFY(waits());
            QDragLeaveEvent leave;
            QCoreApplication::sendEvent(window, &leave);
            QTRY_VERIFY(shown("lesson") && !waits());
        }

        // Values between two stops.
        at(0);
        const QVariant stops = QVariantList{QVariantList{0, 0}, QVariantList{.5, 10}, QVariantList{1, 10}};
        const auto along = [&](qreal time) {
            at(time);
            qreal value = -1;
            QMetaObject::invokeMethod(on().constFirst(), "along", Q_RETURN_ARG(qreal, value), Q_ARG(QVariant, stops));
            return value;
        };
        QCOMPARE(along(0), 0);
        QVERIFY(along(.25) > 0 && along(.25) < 10);
        QCOMPARE(along(.5), 10);
        QCOMPARE(along(1), 10);

        // Drag: the Dock, Finder's window, the photo under the pointer, the photo in the landscape's place.
        at(.16);
        QVERIFY(place("lessonFinderIcon").contains(tip()));
        at(.28);
        QVERIFY(place("lessonFinder").width() > 400);
        QCOMPARE(shown("lessonFinder")->opacity(), 1);
        int photos = 0;
        QStringList names;
        for (auto *child : parts(shown("lessonFinder"))) {
            names.append(child->property("text").toString());
            if (!child->property("source").toString().endsWith(".jpg"))
                continue;
            ++photos;
            QTRY_VERIFY(child->implicitWidth() >= 216); // Sharp on a Retina screen.
        }
        QCOMPARE(photos, 6);
        QVERIFY(names.contains("Favorites"));
        QVERIFY(!shown("lessonPhoto"));
        at(.47);
        const auto held = place("lessonPhoto");
        QVERIFY(held.contains(tip()));
        QVERIFY(stand().contains(held.center()));
        QVERIFY(held.center().x() < place("lessonFinder").left());
        at(.42);
        QVERIFY(place("lessonPhoto").contains(tip()));
        QVERIFY(place("lessonPhoto").left() > held.left());
        at(.8);
        QCOMPARE(place("lessonPhoto"), stand());
        QVERIFY(!shown("lessonFinder"));

        // Right-click: Finder's menu, then ShotView in its Open With list.
        go(2);
        at(.28);
        QVERIFY(!shown("lessonDock"));
        QVERIFY(shown("lessonMenu") && !shown("lessonOpenWith"));
        at(.52);
        QVERIFY(shown("lessonOpenWith"));
        QVERIFY(shown("lessonShotView")->property("lit").toBool());
        QVERIFY(place("lessonShotView").contains(tip()));
        at(.8);
        QCOMPARE(place("lessonPhoto"), stand());

        // Menu: File, with Open Photo… under the pointer.
        go(3);
        at(.17);
        QVERIFY(place("lessonFile").contains(tip()));
        at(.28);
        QVERIFY(!shown("lessonDock"));
        QCOMPARE(place("lessonMenuBar"), QRectF(0, 0, 1440, 32));
        QVERIFY(shown("lessonFileMenu"));
        QVERIFY(shown("lessonOpenPhoto")->property("lit").toBool());
        QVERIFY(place("lessonOpenPhoto").contains(tip()));
        at(.45);
        QVERIFY(shown("lessonFinder"));
        at(.8);
        QCOMPARE(place("lessonPhoto"), stand());

        // Arrows: the right key lights three times, and the next photo stands after each.
        go(4);
        const auto lit = [&](const char *key) { return shown(key)->property("lit").toReal(); };
        const auto standing = [&] {
            QString photo;
            for (auto *item : parts(on().constFirst())) {
                if (item->objectName() == "lessonPassing" && item->isVisible()) {
                    if (item->opacity() < 1 || item->mapRectToScene(item->boundingRect()) != stand())
                        return QString("moving");
                    photo = item->property("source").toString().right(8);
                }
            }
            return photo;
        };
        at(.1);
        QCOMPARE(standing(), "");
        QVERIFY(!shown("lessonPointer"));
        const QList<std::tuple<qreal, qreal, QString>> presses{
            {.22, .3, "2842.jpg"}, {.45, .55, "2846.jpg"}, {.65, .8, "2850.jpg"}};
        for (const auto &[press, after, photo] : presses) {
            at(press);
            QCOMPARE(lit("lessonRightKey"), 1);
            QCOMPARE(lit("lessonLeftKey"), 0);
            at(after);
            QCOMPARE(lit("lessonRightKey"), 0);
            QCOMPARE(standing(), photo);
        }

        // Zoom: larger around the pointer, inside the landscape's place, and back.
        go(5);
        for (const auto &[time, zoom] : {std::pair{.2, 1.}, {.6, 2.6}, {.95, 1.}}) {
            at(time);
            const auto photo = place("lessonZoomed");
            QCOMPARE(place("lessonPhoto"), stand());
            QVERIFY(qAbs(photo.width() - zoom * stand().width()) < .01);
            QVERIFY(qAbs(photo.height() - zoom * stand().height()) < .01);
        }
        at(.6);
        const auto spot = tip();
        const auto large = place("lessonZoomed");
        for (const auto along : {(spot.x() - large.x()) / large.width() - (spot.x() - stand().x()) / stand().width(),
                                 (spot.y() - large.y()) / large.height() - (spot.y() - stand().y()) / stand().height()})
            QVERIFY(qAbs(along) < .001);

        // Default: the bar plays the question, then the Mac's window asks, then the bar says it is done.
        auto *viewer = new FakeDefaultViewer(window);
        window->setProperty("defaultViewer", QVariant::fromValue<QObject *>(viewer));
        QSignalSpy asks(empty, SIGNAL(openRequested()));
        const auto text = [&](const char *name) { return shown(name) ? shown(name)->property("text").toString() : QString(); };
        const auto focused = [&] {
            return window->activeFocusItem() ? window->activeFocusItem()->objectName() : QString();
        };
        const auto current = [&] { return empty->property("lesson").toInt(); };
        const auto ownWords = [&] { return shown("tourBar")->parentItem()->opacity(); };
        // Without movement it shows the Mac's window, and DONE stays.
        go(6);
        on().constFirst()->setProperty("animate", false);
        QVERIFY(shown("lessonMac") && place("lessonUse").contains(tip()));
        QCOMPARE(shown("tourFrame")->parentItem()->property("step").toString(), "");
        QTRY_COMPARE(ownWords(), 1);
        QTRY_COMPARE(shown("tourFrame")->opacity(), 1);
        QVERIFY(!shown("tourQuestion"));
        // A lesson that is on its way out no longer changes the bar.
        at(.1);
        auto *leaving = on().constFirst();
        QMetaObject::invokeMethod(empty, "go", Q_ARG(int, 5));
        leaving->setProperty("time", .55);
        QCOMPARE(shown("tourFrame")->parentItem()->property("step").toString(), "");
        go(6);
        for (const auto *button : {"tourBar", "tourClose"}) {
            shown(button)->forceActiveFocus(Qt::TabFocusReason);
            at(0);
            QTRY_COMPARE(ownWords(), 1);
            QVERIFY(!shown("tourQuestion") && !shown("tourDone") && !shown("lessonMac"));
            at(.28);
            QTRY_COMPARE(ownWords(), 0);
            QCOMPARE(text("tourQuestion"), "ALWAYS OPEN JPEG IN SHOTVIEW?");
            QCOMPARE(text("tourYes"), "YES");
            QVERIFY(shown("tourFrame")->parentItem()->property("lit").toBool());
            QVERIFY(place("tourYes").contains(tip()));
            QCOMPARE(focused(), button);
            at(.55);
            QTRY_COMPARE(shown("tourFrame")->opacity(), 0);
            QTRY_COMPARE(shown("tourFilm")->opacity(), 0);
            QCOMPARE(shown("tourPrevious")->opacity(), 1);
            QVERIFY(shown("tourNext"));
            QVERIFY(shown("lessonMac") && place("lessonUse").contains(tip()));
            QCOMPARE(focused(), button);
            at(.8);
            QTRY_COMPARE(shown("tourFrame")->opacity(), 1);
            QTRY_COMPARE(shown("tourFilm")->opacity(), 1);
            QCOMPARE(text("tourDone"), "✓  JPEG");
            QVERIFY(!shown("tourQuestion") && !shown("lessonMac"));
            QCOMPARE(focused(), button);
            at(.98);
            QTRY_COMPARE(ownWords(), 1);
            QCOMPARE(text("tourStep"), "6 OF 6");
            QCOMPARE(text("tourBar"), "DONE");
            QTRY_VERIFY(!shown("tourDone"));
            QCOMPARE(focused(), button);
        }

        // It is a picture: the drawn answers do nothing, and every way out still works.
        const auto pause = [] { QTest::qWait(QGuiApplication::styleHints()->mouseDoubleClickInterval() + 50); };
        at(.28);
        click("tourYes");
        QCOMPARE(current(), 6);
        for (const qreal time : {.55, .8}) {
            at(time);
            for (const auto *hidden : {"tourBar", "tourClose"}) {
                QTest::mouseClick(window, Qt::LeftButton, {}, place(hidden).center().toPoint());
                QCOMPARE(current(), 6);
            }
        }
        at(.6);
        click("lessonUse"); // The landscape is behind it.
        QCOMPARE(current(), 0);
        for (const qreal time : {.28, .55, .8}) {
            for (const auto &leave : std::initializer_list<std::function<void()>>{
                     [&] { QTest::keyClick(window, Qt::Key_Left); }, [&] { click("tourPrevious"); },
                     [&] { QTest::keyClick(window, Qt::Key_Escape); },
                     [&] { QTest::mouseClick(window, Qt::LeftButton, {}, (stand().topLeft() + QPointF(9, 9)).toPoint()); }}) {
                pause();
                go(6);
                at(time);
                leave();
                QVERIFY(current() == 5 || current() == 0);
                if (!current()) {
                    QTRY_VERIFY(!shown("tourFrame"));
                    go(1);
                }
                // The bar is the tour's again.
                QTRY_COMPARE(shown("tourFrame")->opacity(), 1);
                QTRY_COMPARE(ownWords(), 1);
            }
        }
        // DONE keeps the keyboard behind the drawing, and works with it.
        pause();
        go(6);
        at(.55);
        shown("tourBar")->forceActiveFocus(Qt::TabFocusReason);
        QTest::keyClick(window, Qt::Key_Space);
        QCOMPARE(current(), 0);
        pause();
        go(6);
        at(.28);
        click("tourClose");
        QCOMPARE(current(), 0);
        QCOMPARE(window->findChild<QQuickItem *>("tourFrame")->parentItem()->property("step").toString(), "ask"); // It fades out as it was.
        QTRY_VERIFY(!shown("tourBar"));
        go(1);
        QTRY_VERIFY(shown("tourBar"));
        QTRY_COMPARE(ownWords(), 1);
        go(0);
        QVERIFY(viewer->requests.isEmpty());
        QCOMPARE(asks.count(), 0);
        pause();

        // For a screen reader, a lesson is one sentence.
        for (int i = 1; i <= 6; ++i) {
            go(i);
            at(still[i - 1]);
            auto *reader = QAccessible::queryAccessibleInterface(on().constFirst());
            QVERIFY(reader);
            QVERIFY(reader->text(QAccessible::Name).endsWith('.'));
            QCOMPARE(reader->childCount(), 0);
        }

        // A click on the picture is a click on what is behind it. Nothing in it takes the keyboard.
        QSignalSpy closed(session.get(), &ViewerSession::closeRequested);
        QSignalSpy opens(empty, SIGNAL(openRequested()));
        for (const auto *name : {"lessonFinder", "lessonPointer"}) {
            go(1);
            at(.28);
            QTest::mouseClick(window, Qt::LeftButton, {}, place(name).center().toPoint());
            QCOMPARE(empty->property("lesson").toInt(), 0);
            QVERIFY(!shown("lesson"));
            QTest::qWait(QGuiApplication::styleHints()->mouseDoubleClickInterval() + 50);
        }
        QCOMPARE(closed.count(), 0);
        QCOMPARE(opens.count(), 0);

        // In every window and with the Dock on any side, all of it stays inside, and only the pointer crosses the bar.
        struct Fit {
            const char *name;
            QSize size;
            QMargins margins;
        };
        for (const auto &[name, size, margins] :
             {Fit{"1440x900", {1440, 900}, {0, 32, 0, 90}}, Fit{"900x600", {900, 600}, {0, 32, 0, 90}},
              Fit{"left", {1440, 900}, {80, 32, 0, 0}}, Fit{"right", {900, 600}, {0, 32, 80, 0}},
              Fit{"hidden", {1440, 900}, {0, 32, 0, 0}}, Fit{"large", {1440, 900}, {0, 32, 0, 160}},
              Fit{"700x900", {700, 900}, {0, 32, 0, 90}}, Fit{"440x340", {440, 340}, {0, 32, 0, 90}},
              Fit{"440x340-left", {440, 340}, {80, 32, 0, 0}}}) {
            window->setGeometry({{30, 20}, size});
            QTRY_COMPARE(window->size(), size);
            guide->margins = margins;
            guide->readReserved();
            const QRectF all({}, size);
            const auto room = all.marginsRemoved(margins);
            QTRY_COMPARE(QRectF(guide->room()), room);
            QTRY_COMPARE(place("openPhoto"), stand());
            for (int i = 1; i <= 6; ++i) {
                go(i);
                QTRY_COMPARE(place("tourFrame").center().y(), empty->property("row").toReal());
                QTRY_COMPARE(place("openPhoto"), stand());
                for (int percent = 0; percent <= 100; percent += 4) {
                    at(percent / 100.);
                    for (const auto *part : {"lessonDock", "lessonFinder", "lessonPhoto", "lessonMenu",
                                             "lessonOpenWith", "lessonMenuBar", "lessonFileMenu", "lessonKeys",
                                             "lessonPassing", "lessonMac"}) {
                        const auto here = place(part);
                        if (here.isNull())
                            continue;
                        const auto what = QString("%1 %2 at %3").arg(name, part).arg(percent).toUtf8();
                        // It grows out of the Dock, and the menu bar slides in from above.
                        // The Dock comes in over the filmstrip, as the real one does.
                        if (part == QByteArray("lessonDock"))
                            continue;
                        const bool growing = i == 1 && percent < 26 && part == QByteArray("lessonFinder");
                        QVERIFY2(growing || part == QByteArray("lessonMenuBar") || all.contains(here), what);
                        QVERIFY2(growing || !here.intersects(place("tourFrame")), what);
                        const auto words = shown("giantWords")->parentItem()->property("secondLine").toReal();
                        const bool below = part == QByteArray("lessonFinder") || part == QByteArray("lessonKeys")
                                           || part == QByteArray("lessonMac");
                        QVERIFY2(growing || !below || here.top() >= stand().top() + words * stand().width() / 1080, what);
                    }
                    for (auto *shadow : parts(on().constFirst())) {
                        if (shadow->objectName() != "lessonShadow")
                            continue;
                        qreal opacity = 1;
                        for (auto *item = shadow; item; item = item->parentItem())
                            opacity *= item->isVisible() ? item->opacity() : 0;
                        const auto dark = shadow->mapRectToScene(shadow->childrenRect());
                        const auto what = QString("%1 %2 at %3").arg(name).arg(i).arg(percent).toUtf8();
                        QVERIFY2(opacity == 0 || (i == 1 && percent < 26) || !dark.intersects(place("tourFrame")), what);
                    }
                    if (auto *pointer = shown("lessonPointer"))
                        QVERIFY(all.contains(pointer->mapToScene({0, 0})));
                }
            }
            go(1);
            at(.16);
            const auto dock = place("lessonDock");
            QVERIFY(all.contains(dock));
            QVERIFY(dock.contains(place("lessonFinderIcon").center()));
            QVERIFY(place("lessonFinderIcon").contains(tip()));
            if (margins.left())
                QVERIFY(dock.right() <= room.left());
            else if (margins.right())
                QVERIFY(dock.left() >= room.right());
            else if (margins.bottom())
                QVERIFY(dock.top() >= room.bottom());
            if (qEnvironmentVariableIsSet("SHOTVIEW_CAPTURE")) {
                const QList<QList<int>> moments{{2, 8, 20, 28, 47, 65, 80, 98}, {2, 8, 28, 40, 52, 60, 80, 98}, {2, 16, 28, 45, 60, 80, 98},
                                                  {10, 22, 30, 45, 65, 80, 97}, {8, 20, 36, 46, 60, 78, 95}, {5, 15, 18, 28, 41, 55, 67, 80, 98}};
                for (int i = 1; i <= 6; ++i) {
                    go(i);
                    QTest::qWait(1100);
                    for (const int percent : moments[i - 1]) {
                        at(percent / 100.);
                        QTest::qWait(350); // The bar fades.
                        capture(QString("%1-%2-%3").arg(name).arg(i).arg(percent, 2, 10, QChar('0')));
                    }
                }
            }
        }
    }

    void leaveLastLesson_data()
    {
        QTest::addColumn<qreal>("time");
        QTest::newRow("ask") << .28;
        QTest::newRow("waiting") << .55;
        QTest::newRow("done") << .8;
    }

    // While the bar plays the question, the tour may end or be covered from outside.
    void leaveLastLesson()
    {
        QFETCH(qreal, time);
        desktop.reset(); // It would fill the screen again.
        auto *guide = new FakeFinderGuide(window);
        window->setProperty("finderGuide", QVariant::fromValue<QObject *>(guide));
        auto *viewer = new FakeDefaultViewer(window);
        window->setProperty("defaultViewer", QVariant::fromValue<QObject *>(viewer));
        const auto shown = [&](const char *name) { return visualItem(window->contentItem(), name); };
        QTRY_VERIFY(shown("showMeHow"));
        auto *empty = shown("openPhoto")->parentItem();
        auto *frame = window->findChild<QQuickItem *>("tourFrame");
        auto *film = window->findChild<QQuickItem *>("tourFilm");
        auto *strip = frame->parentItem();
        const auto step = [&] { return strip->property("step").toString(); };
        const auto play = [&] {
            QMetaObject::invokeMethod(empty, "go", Q_ARG(int, 6));
            QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete); // the lesson before
            auto *lesson = empty->findChild<QQuickItem *>("lesson");
            lesson->setProperty("animate", true);
            lesson->setProperty("paused", true);
            lesson->setProperty("time", time);
            QCOMPARE(step(), QTest::currentDataTag());
            QTRY_COMPARE(frame->opacity(), step() == "waiting" ? 0 : 1);
        };

        // Preferences only covers it, and the clock goes on where it stood.
        if (!session->reducedMotion()) {
            QMetaObject::invokeMethod(empty, "go", Q_ARG(int, 6));
            QTRY_COMPARE_WITH_TIMEOUT(step(), QTest::currentDataTag(), 9000);
            auto *settings = window->findChild<QObject *>("settings");
            QVERIFY(QMetaObject::invokeMethod(window, "showSettings"));
            QTRY_VERIFY(!strip->isVisible());
            QTRY_VERIFY(settings->property("opened").toBool());
            QCOMPARE(step(), QTest::currentDataTag());
            QVERIFY(QMetaObject::invokeMethod(settings, "close"));
            QTRY_COMPARE(strip->opacity(), 1);
            QCOMPARE(empty->property("lesson").toInt(), 6);
            QCOMPARE(step(), QTest::currentDataTag());
            QTRY_COMPARE(frame->opacity(), step() == "waiting" ? 0 : 1);
        }

        // Finder in front ends it. The strip fades out as it was, and returns with its own words.
        guide->finderInFront(true);
        QCOMPARE(empty->property("lesson").toInt(), 0);
        QVERIFY(!session->touring());
        QCOMPARE(step(), QTest::currentDataTag());
        QTRY_VERIFY(!strip->isVisible());
        guide->finderInFront(false);
        QTRY_VERIFY(shown("showMeHow"));
        QMetaObject::invokeMethod(empty, "go", Q_ARG(int, 1));
        QTRY_COMPARE(strip->opacity(), 1);
        QCOMPARE(step(), "");
        QCOMPARE(shown("tourBar")->property("text").toString(), "NEXT");
        for (auto *item : {frame, film, shown("tourBar")->parentItem()})
            QTRY_COMPARE(item->opacity(), 1);
        QVERIFY(!shown("tourQuestion") && !shown("tourDone"));

        // So does a photo.
        play();
        open(QStringLiteral(SAMPLE_DIR "/IMG_2846.jpg"));
        QCOMPARE(empty->property("lesson").toInt(), 0);
        QVERIFY(!session->touring());
        QVERIFY(!strip->isVisible() && !shown("lesson"));
        QVERIFY(viewer->requests.isEmpty());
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
        auto *question = window->findChild<QQuickItem *>("defaultQuestion");
        QVERIFY(accept && film && question);
        QVERIFY(!window->findChild<QObject *>("chooseDefault")); // Preferences has the other formats.
        const auto settled = [&] { return accept->isVisible() && qFuzzyCompare(accept->parentItem()->opacity(), 1); };

        auto *viewer = attach();
        // The first visit asks too, once the photo has been open for a moment.
        open(photo);
        QVERIFY(viewer->offer().isEmpty() && !accept->isVisible());
        QTRY_COMPARE(viewer->offer(), "ask");
        QTRY_VERIFY(settled());
        QVERIFY(film->isVisible()); // The photos stay on both sides.
        QCOMPARE(question->property("text").toString(), "ALWAYS OPEN JPEG IN SHOTVIEW?");
        QCOMPARE(accept->property("text").toString(), "YES");
        QVERIFY(!accept->hasActiveFocus()); // Unlike the Trash question, it takes no keys.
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
        QTest::keyClick(window, Qt::Key_Escape); // Closes the question, not ShotView.
        QVERIFY(viewer->offer().isEmpty() && viewer->requests.isEmpty() && window->isVisible());
        QCOMPARE(session->fileName(), "IMG_2846.jpg");

        QSettings().setValue("defaultOffers/JPEG", "2026-01-01");
        viewer = attach();
        viewer->offerFor(photo);
        QTRY_VERIFY(settled());
        click("declineDefault");
        QVERIFY(viewer->offer().isEmpty() && viewer->requests.isEmpty() && window->isVisible());
        QCOMPARE(QSettings().value("defaultOffers/JPEG").toString(), "closed");

        // Preferences or Finder can answer the question too, with a yes or a no.
        for (const bool yes : {true, false}) {
            QSettings().remove("defaultOffers/JPEG");
            viewer = attach();
            viewer->offerFor(photo);
            QCOMPARE(viewer->offer(), "ask");
            viewer->makeDefault("JPEG");
            if (yes)
                viewer->remaining->remove("JPEG");
            viewer->finished();
            QCOMPARE(viewer->offer(), "");
            QCOMPARE(QSettings().value("defaultOffers/JPEG").toString(), "closed");
        }
        QSettings().remove("defaultOffers/JPEG");
        viewer = attach();
        viewer->offerFor(photo);
        viewer->remaining->remove("JPEG");
        viewer->refresh();
        QCOMPARE(viewer->offer(), "");

        viewer = attach();
        viewer->offerFor("clip.mov");
        QVERIFY(viewer->offer().isEmpty());

        // The longest name a format can have, its identifier, shrinks to fit a narrow window.
        QSettings().clear();
        desktop.reset(); // It would fill the screen again.
        const auto size = window->size();
        const auto restore = qScopeGuard([&] { window->setGeometry({{}, size}); });
        window->setGeometry({{}, QSize(900, 600)});
        QTRY_COMPARE(window->size(), QSize(900, 600));
        viewer = attach();
        viewer->known = {{"com.hasselblad.3fr-raw-image", "public.jpeg"}};
        viewer->remaining = viewer->known;
        viewer->offerFor(photo);
        QTRY_VERIFY(settled());
        QVERIFY(question->property("text").toString().contains("com.hasselblad.3fr-raw-image"));
        QTRY_VERIFY(question->property("contentHeight").toReal() <= question->height()
                    && question->property("contentWidth").toReal() <= question->width());
    }

    void defaultOfferWaitsForMacOS()
    {
        QTemporaryDir folder;
        for (auto name : {"a.jpg", "b.jpg", "c.jpg"})
            QVERIFY(QFile::copy(QStringLiteral(SAMPLE_DIR "/IMG_2845.jpg"), folder.filePath(name)));
        const auto answer = [] {
            macosAsks = false;
            macosAsks.notify_all();
        };
        const auto cleanup = qScopeGuard(answer);
        auto *film = window->findChild<QQuickItem *>("filmstrip");
        QVERIFY(film);
        auto *viewer = new FakeDefaultViewer(window);
        window->setProperty("defaultViewer", QVariant::fromValue<QObject *>(viewer));

        macosAsks = true;
        session->openPath(folder.filePath("b.jpg"));
        QTRY_VERIFY(!session->imageSource().isEmpty());
        QTest::qWait(2300);
        QCOMPARE(viewer->offer(), "");
        QCOMPARE(foldersWaiting.load(), 1);
        answer();
        QTest::mouseMove(window, {200, 310}); // Wake the controls, which fade when idle.
        QTRY_VERIFY(film->isVisible());
        QTest::qWait(2300);
        QCOMPARE(viewer->offer(), ""); // The folder was this visit's question.
    }

    void filmstripWaitsForTheFolder()
    {
        QTemporaryDir folder;
        for (int i = 10; i < 50; ++i)
            QVERIFY(QFile::copy(QStringLiteral(SAMPLE_DIR "/IMG_2845.jpg"), folder.filePath(QString("%1.jpg").arg(i))));
        const auto answer = [] {
            macosAsks = false;
            macosAsks.notify_all();
        };
        const auto cleanup = qScopeGuard(answer);
        auto *film = window->findChild<QQuickItem *>("filmstrip");
        QVERIFY(film);
        auto *frame = film->parentItem();

        macosAsks = true;
        open(folder.filePath("30.jpg"));
        QTRY_COMPARE(foldersWaiting.load(), 1);
        QTest::mouseMove(window, {200, 300}); // Wake the controls, which fade when idle.
        QTRY_VERIFY(visualItem(window->contentItem(), "shareButton"));
        QVERIFY(!film->isVisible());

        // The whole folder fades in at once, with the open photo already in its place.
        QList<double> opacities;
        double away = 0;
        const auto frames = connect(window, &QQuickWindow::beforeRendering, window, [&] {
            if (!film->isVisible() || frame->opacity() == 0)
                return;
            opacities.append(frame->opacity());
            for (auto *tile : film->property("contentItem").value<QQuickItem *>()->childItems()) {
                if (tile->property("selected").toBool())
                    away = std::max<double>(away, std::abs(tile->mapToItem(film, {tile->width() / 2, 0}).x() - film->width() / 2));
            }
        }, Qt::DirectConnection);
        answer();
        QTRY_VERIFY(film->isVisible());
        QCOMPARE(film->property("count").toInt(), 40);
        QTRY_COMPARE(frame->opacity(), 1.);
        QTest::qWait(50);
        disconnect(frames);
        QVERIFY(opacities.constFirst() < 1);
        QVERIFY(std::ranges::is_sorted(opacities));
        QVERIFY2(away <= 1, qPrintable(QString::number(away)));

        // Another photo of the same folder, opened from Finder, leaves the filmstrip where it is.
        int hidden = 0;
        const auto later = connect(window, &QQuickWindow::beforeRendering, window,
                                   [&] { hidden += !film->isVisible() || frame->opacity() < 1; }, Qt::DirectConnection);
        open(folder.filePath("31.jpg"));
        QTRY_VERIFY(!session->folderReading());
        QTest::qWait(50);
        disconnect(later);
        QCOMPARE(hidden, 0);
    }

    void declinedFolderShowsThePhotoAlone()
    {
        QTemporaryDir locked;
        for (auto name : {"a.jpg", "b.jpg"})
            QVERIFY(QFile::copy(QStringLiteral(SAMPLE_DIR "/IMG_2845.jpg"), locked.filePath(name)));
        const auto all = QFile::permissions(locked.path());
        // Known files stay reachable, but the folder can't be listed.
        QVERIFY(QFile::setPermissions(locked.path(), QFile::ExeOwner));
        const auto unlock = qScopeGuard([&] { QFile::setPermissions(locked.path(), all); });
        auto *film = window->findChild<QQuickItem *>("filmstrip");
        QVERIFY(film);
        open(locked.filePath("b.jpg"));
        QTest::mouseMove(window, {200, 300}); // Wake the controls, which fade when idle.
        QTRY_VERIFY(film->isVisible());
        QTRY_COMPARE(film->parentItem()->opacity(), 1.);
        QCOMPARE(film->property("count").toInt(), 1);
        QVERIFY(session->error().isEmpty());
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
        auto *page = window->findChild<QQuickItem *>("settingsPage");
        QVERIFY(panel && page);
#ifdef Q_OS_MACOS
        auto *viewer = new FakeDefaultViewer(window);
        viewer->known = {};
        for (const auto &name : QString("JPEG HEIC PNG TIFF WEBP GIF AVIF HEIF APNG JFIF JXL JP2 BMP EXR PIC CR3 CR2 "
                                        "CRW NEF NRW ARW SR2 SRF RAF RW2 RAW ORF RWL PEF 3FR FFF IIQ SRW X3F STI GPR DCR "
                                        "KDC MRW MDC MOS ERF DNG").split(' '))
            viewer->known.insert(name, name);
        viewer->remaining = viewer->known;
        viewer->remaining->remove("CR3");
        window->setProperty("defaultViewer", QVariant::fromValue<QObject *>(viewer));
#endif
        QTemporaryDir folder;
        open(QStringLiteral(SAMPLE_DIR "/IMG_2845.jpg"));
        const auto show = [&] {
            QVERIFY(QMetaObject::invokeMethod(window, "showSettings"));
            QTRY_VERIFY(panel->property("opened").toBool());
            QVERIFY(!window->grabWindow().isNull());
        };
        const auto go = [&](int setting) {
            QVERIFY(QMetaObject::invokeMethod(panel, "go", Q_ARG(int, setting)));
            QCOMPARE(panel->property("at").toInt(), setting);
            QVERIFY(!window->grabWindow().isNull());
        };
        const auto capture = [&](const QString &name) {
            if (!qEnvironmentVariableIsSet("SHOTVIEW_CAPTURE"))
                return;
            QTest::qWait(600);
            QVERIFY(window->grabWindow().save("settings-" + name + ".png"));
        };
        // Every word of every setting stands on the page, and the page inside the window.
        const auto fits = [&] {
            const QRectF bounds = page->mapRectToScene(page->boundingRect());
            QVERIFY(QRectF({}, QSizeF(window->size())).contains(bounds));
            QList<QRectF> words;
            const std::function<void(QQuickItem *)> check = [&](QQuickItem *parent) {
                for (auto *child : parent->childItems()) {
                    const auto name = child->objectName();
                    if (child->isVisible() && (name.startsWith("choice") || name.startsWith("heading") || name.endsWith("Pane") || name.startsWith("shortcut") && name != "shortcutKeys" || name.startsWith("about") || name == "settingsDim" || name == "settingsUnit") && child->width() > 0) {
                        const auto rect = child->mapRectToScene(child->boundingRect());
                        QVERIFY2(bounds.contains(rect),
                                 qPrintable(QString("%1 of %2").arg(name).arg(panel->property("at").toInt())));
                        // Nothing stands on anything else, but for the empty edges of a line.
                        const auto ink = rect.adjusted(2, rect.height() * .2, -2, -rect.height() * .2);
                        for (const auto &other : std::as_const(words))
                            QVERIFY2(!other.intersects(ink), qPrintable(QString("%1 of %2").arg(name).arg(panel->property("at").toInt())));
                        words.append(ink);
                    }
                    check(child);
                }
            };
            check(page);
            QVERIFY(!words.isEmpty());
        };
        show();
        // The page is the photo.
        auto *photo = window->findChild<QQuickItem *>("mainPhoto");
        const auto covered = page->mapRectToScene(page->boundingRect());
        const auto beneath = photo->mapRectToScene(photo->boundingRect());
        QVERIFY(qAbs(covered.left() - beneath.left()) < 2 && qAbs(covered.width() - beneath.width()) < 2);

        // A click changes a choice at once, and pointing at a frame opens its last setting.
        go(4);
        click("choice1");
        QVERIFY(session->loop());
        click("choice0");
        QVERIFY(!session->loop());
        click("headingSTACK");
        click("choice0");
        QVERIFY(session->groupRaw());
        session->setGroupRaw(false);
        const int slides = panel->property("first").toInt() ? 2 : 3;
        const auto frame = QString("frame%1").arg(slides).toUtf8();
        click(frame.constData());
        QCOMPARE(panel->property("at").toInt(), 11);
        QTest::keyClick(window, Qt::Key_Left);
        QCOMPARE(panel->property("at").toInt(), 10);
        go(3);
        go(12);
        auto *browsing = visualItem(window->contentItem(), QString("frame%1").arg(slides - 2));
        const auto middle = browsing->mapToScene(browsing->boundingRect().center()).toPoint();
        QTest::mouseMove(window, middle - QPoint(9, 0));
        QTest::mouseMove(window, middle);
        QTRY_COMPARE(panel->property("at").toInt(), 3);
        // Words that appear under a pointer at rest stay as they are.
        QTest::qWait(200);
        QCOMPARE(panel->property("at").toInt(), 3);

#ifdef Q_OS_MACOS
        // The arrow keys walk the formats, and leave them from the first row.
        const auto focused = [&] { return window->activeFocusItem()->objectName(); };
        go(0);
        QTest::keyClick(window, Qt::Key_Down);
        QCOMPARE(focused(), "formatJPEGPane");
        QTest::keyClick(window, Qt::Key_Right);
        QCOMPARE(focused(), "formatHEICPane");
        QTest::keyClick(window, Qt::Key_Down);
        QVERIFY(focused() != "formatHEICPane" && focused().endsWith("Pane"));
        QTest::keyClick(window, Qt::Key_Return);
        QCOMPARE(viewer->requests.size(), 1);
        viewer->finished();
        QTest::keyClick(window, Qt::Key_Up);
        QTest::keyClick(window, Qt::Key_Up);
        QCOMPARE(focused(), "settingsPage");
        QTest::keyClick(window, Qt::Key_Right);
        QCOMPARE(panel->property("at").toInt(), 1);
#endif
        // The keyboard reaches every choice.
        go(2);
        QTest::keyClick(window, Qt::Key_Down);
        QTest::keyClick(window, Qt::Key_Down);
        QTest::keyClick(window, Qt::Key_Return);
        QCOMPARE(session->sortMode(), 1);
        QTest::keyClick(window, Qt::Key_Down);
        QTest::keyClick(window, Qt::Key_Space);
        QCOMPARE(session->sortMode(), 2);
        session->setSortMode(0);
        QTest::keyClick(window, Qt::Key_Right);
        QCOMPARE(panel->property("at").toInt(), 3);

        go(6);
        click("choice1");
        QVERIFY(!session->confirmTrash());
        click("choice0");
        QVERIFY(session->confirmTrash());

        go(8);
        QCOMPARE(session->hideControlsAfter(), 2);
        click("choice2");
        QCOMPARE(session->hideControlsAfter(), 3);

        // The desktop darkens under a drag or the arrow keys.
        go(7);
        session->setDim(41);
        QTest::keyClick(window, Qt::Key_Down);
        QTest::keyClick(window, Qt::Key_Left);
        QCOMPARE(session->dim(), 40);
        auto *dark = window->findChild<QQuickItem *>("settingsDim");
        QTest::mouseClick(window, Qt::LeftButton, {}, dark->mapToScene({dark->width() * .7, dark->height() / 2}).toPoint());
        QVERIFY(qAbs(session->dim() - 70) <= 1);

        // Any time up to an hour, never below a second, by click, typing or scrolling.
        go(11);
        click("choice0");
        QCOMPARE(session->interval(), 2);
        type("45");
        QCOMPARE(session->interval(), 45);
        QTest::wheelEvent(window, page->mapToScene({page->width() / 2, page->height() / 2}), {0, -120});
        QCOMPARE(session->interval(), 60);
        QTest::qWait(950);
        type("9999");
        QCOMPARE(session->interval(), 3600);
        session->setInterval(4);

        // Hiding the filmstrip also works on the photo that is open.
        go(9);
        click("choice1");
        QVERIFY(!window->property("strip").toBool());
        click("choice0");
        QVERIFY(window->property("strip").toBool());
        go(10);
        click("choice1");
        QVERIFY(!session->maps());
        click("choice0");
        QVERIFY(session->maps());

        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!panel->property("visible").toBool());
        show();
        QTest::mouseClick(window, Qt::LeftButton, {}, {4, 4}); // Outside closes Preferences, not the viewer.
        QTRY_VERIFY(!panel->property("visible").toBool());
        QVERIFY(window->isVisible());
        show();
        click("settingsClose");
        QTRY_VERIFY(!panel->property("visible").toBool());

        // Wide, tall and tiny photos hold them all.
        panel->setProperty("animate", false); // Words on the move are not in place yet.
        QImage tiny(120, 80, QImage::Format_RGB32);
        tiny.fill(Qt::white);
        QVERIFY(tiny.save(folder.filePath("tiny.png")));
        const auto last = panel->property("all").toList().size() - 1;
        QCOMPARE(last, 14);
        for (const auto &path : {QStringLiteral(SAMPLE_DIR "/IMG_2845.jpg"), QStringLiteral(SAMPLE_DIR "/IMG_2843.jpg"), folder.filePath("tiny.png")}) {
            session->openUrl(QUrl::fromLocalFile(path));
            QTRY_VERIFY(!session->busy());
            QVERIFY(QMetaObject::invokeMethod(panel, "go", Q_ARG(int, panel->property("first").toInt())));
            show();
#ifdef Q_OS_MACOS
            // A pane for each format, with no gap in any row.
            qreal area = 0;
            QQuickItem *grid = nullptr;
            for (const auto &name : viewer->known.keys()) {
                auto *pane = visualItem(page, "format" + name + "Pane");
                QVERIFY2(pane, qPrintable(name));
                area += pane->width() * pane->height();
                grid = pane->parentItem();
            }
            QVERIFY(qAbs(area - grid->width() * grid->height()) < 2);
            QTRY_COMPARE(grid->findChild<QQuickItem *>("calmPhoto")->property("status").toInt(), 1);
#endif
            for (int setting = panel->property("first").toInt(); setting <= last; ++setting) {
                if (setting != panel->property("at").toInt())
                    go(setting);
                fits();
                if (setting == 11) {
                    session->setInterval(3600); // The widest numbers.
                    QVERIFY(!window->grabWindow().isNull());
                    fits();
                    session->setInterval(4);
                }
                capture(QFileInfo(path).baseName() + QString("-%1").arg(setting));
                if (setting == 13) {
                    click("shortcutCMD");
                    fits();
                    capture(QFileInfo(path).baseName() + "-more");
                    click("shortcutCMD");
                }
            }
            QTest::keyClick(window, Qt::Key_Escape);
            QTRY_VERIFY(!panel->property("visible").toBool());
        }
    }

    void shortcutKeys()
    {
        auto *panel = window->findChild<QObject *>("settings");
        auto *page = window->findChild<QQuickItem *>("settingsPage");
        panel->setProperty("animate", false); // A key fading in can't be clicked yet.
        QTemporaryDir folder;
        const auto path = folder.filePath("1.jpg");
        QVERIFY(QFile::copy(QStringLiteral(SAMPLE_DIR "/IMG_2845.jpg"), path));
        open(path);
        QTest::keyClick(window, Qt::Key_Question);
        QTRY_VERIFY(panel->property("opened").toBool());
        QCOMPARE(panel->property("at").toInt(), 13);
        const auto name = [&](const QString &key) {
            auto *item = visualItem(page, "shortcutName" + key);
            return item ? item->property("text").toString() : QString();
        };
        QCOMPARE(name("R"), "ROTATE");
        QCOMPARE(name("CMD"), "MORE");

        // Holding the key and clicking it show the same. Letting go ends only the first.
        QTest::keyPress(window, Qt::Key_Control);
        QCOMPARE(name("S"), "SAVE ROTATION");
        QCOMPARE(name("R"), "");
        QTest::keyRelease(window, Qt::Key_Control);
        QCOMPARE(name("R"), "ROTATE");
        click("shortcutCMD");
        QCOMPARE(name("S"), "SAVE ROTATION");
#ifdef Q_OS_MACOS
        click("shortcutSHIFT");
        QCOMPARE(name("R"), "SHOW IN FINDER");
        click("shortcutSHIFT");
        click("shortcutALT");
        QCOMPARE(name("C"), "COPY PATH");
#endif
        click("shortcutCMD");
        QCOMPARE(name("R"), "ROTATE");

        // Pressing keys here changes nothing.
        const auto rotation = session->rotation();
        const auto favorite = session->favorite();
        const auto strip = window->property("strip");
        for (const auto key : {Qt::Key_R, Qt::Key_H, Qt::Key_T, Qt::Key_G, Qt::Key_Space, Qt::Key_Delete, Qt::Key_Backspace, Qt::Key_Down})
            QTest::keyClick(window, key);
        QTest::keyClick(window, Qt::Key_S, Qt::ControlModifier);
        QCOMPARE(session->rotation(), rotation);
        QCOMPARE(session->favorite(), favorite);
        QCOMPARE(window->property("strip"), strip);
        QVERIFY(!window->property("grid").toBool() && !session->playing());
        QVERIFY(QFile::exists(path));
        QCOMPARE(panel->property("at").toInt(), 13);

        // A click is forgotten when the page closes.
        click("shortcutCMD");
        QTest::keyClick(window, Qt::Key_Left);
        QCOMPARE(panel->property("at").toInt(), 12);
        QTest::keyClick(window, Qt::Key_Right);
        QCOMPARE(name("R"), "ROTATE");
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!panel->property("visible").toBool());
    }

    void emptyViewer()
    {
        auto *button = window->findChild<QQuickItem *>("openPhoto");
        QVERIFY(button);
        QTRY_VERIFY(button->isVisible());
        QVERIFY(!window->findChild<QQuickItem *>("openPhotos")->isVisible());
        QSignalSpy closed(session.get(), &ViewerSession::closeRequested);
        QTest::mouseClick(window, Qt::LeftButton, {}, {4, window->height() / 2});
        QCOMPARE(closed.count(), 0);
        desktop.reset(); // It would resize the window to fill the display again.
        for (const auto size : {QSize(440, 340), QSize(700, 900), QSize(1024, 640)}) {
            window->setGeometry({{}, size});
            QTRY_COMPARE(window->size(), size);
            QTRY_VERIFY(button->width() > 0 && button->y() >= 0 && button->x() >= 0);
            QTRY_VERIFY(button->y() + button->height() <= size.height());
            QTRY_VERIFY(button->x() + button->width() <= size.width());
            const auto capture = [&](const QString &name) {
                if (qEnvironmentVariableIsSet("SHOTVIEW_CAPTURE")) {
                    QTest::qWait(1000);
                    QVERIFY(window->grabWindow().save(QString("%1-%2.png").arg(name).arg(size.width())));
                }
            };
            capture("empty");
            // Preferences fits every window too.
            auto *panel = window->findChild<QObject *>("settings");
            auto *page = window->findChild<QQuickItem *>("settingsPage");
            QVERIFY(QMetaObject::invokeMethod(window, "showSettings"));
            QTRY_VERIFY(panel->property("opened").toBool());
            const auto bounds = page->mapRectToScene(page->boundingRect());
            QVERIFY(QRectF({}, QSizeF(size)).contains(bounds));
            for (int setting = 1; setting < 13; ++setting) {
                QVERIFY(QMetaObject::invokeMethod(panel, "go", Q_ARG(int, setting)));
                QVERIFY(!window->grabWindow().isNull());
                auto *word = visualItem(page, setting == 7 ? "settingsDim" : "choice1");
                QVERIFY(word && bounds.contains(word->mapRectToScene(word->boundingRect()).center()));
                if (setting == 2 || setting == 7)
                    capture(QString("empty-settings-%1").arg(setting));
            }
            QVERIFY(QMetaObject::invokeMethod(panel, "go", Q_ARG(int, 13)));
            QVERIFY(!window->grabWindow().isNull());
            for (const auto *key : {"shortcut1", "shortcutDELETE", "shortcutNameRIGHT", "shortcutNameCMD"}) {
                auto *cap = visualItem(page, key);
                QVERIFY2(cap && bounds.contains(cap->mapRectToScene(cap->boundingRect())), key);
            }
            capture("empty-settings-13");
            QTest::keyClick(window, Qt::Key_Escape);
            QTRY_VERIFY(!panel->property("visible").toBool());
        }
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
        QVERIFY(window->property("infoShown").toBool());
        QTRY_VERIFY(session->details().contains("2.jpg"));
        QTest::keyClick(window, Qt::Key_Escape);
        QVERIFY(!window->property("infoShown").toBool());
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

    void stackSwitch()
    {
        QTemporaryDir folder;
        for (const auto name : {"1.jpg", "2.jpg", "3.jpg"})
            QVERIFY(replaceFile(folder.filePath(name), first));
        for (const auto name : {"1.dng", "2.dng"})
            QVERIFY(replaceFile(folder.filePath(name), grayDng({512, 256}, 1)));
        session->setGroupRaw(true);
        open(folder.filePath("1.jpg"));
        QTRY_COMPARE(session->count(), 3);
        auto *film = window->findChild<QQuickItem *>("filmstrip");
        auto *turn = window->findChild<QQuickItem *>("pairTurn");
        const auto edge = [&](const char *name) { return visualItem(film, name) != nullptr; };
        // Going down with the JPEG in front changes nothing.
        QTest::keyClick(window, Qt::Key_Down);
        QCOMPARE(session->fileName(), "1.jpg");
        QTRY_VERIFY(edge("pairAbove") && !edge("pairBelow"));

        QTest::keyClick(window, Qt::Key_Up);
        QCOMPARE(session->fileName(), "1.dng");
        QVERIFY(turn->isVisible());
        QTRY_VERIFY(!turn->isVisible() && !session->busy());
        QTRY_VERIFY(edge("pairBelow") && !edge("pairAbove"));
        QTest::keyClick(window, Qt::Key_Up);
        QCOMPARE(session->fileName(), "1.dng");
        // The next stack shows its RAW as well.
        QTest::keyClick(window, Qt::Key_Right);
        QCOMPARE(session->fileName(), "2.dng");
        QVERIFY(!turn->isVisible());
        QTRY_VERIFY(!session->busy());

        // Back before the photo has turned: the JPEG stays.
        QTest::keyClick(window, Qt::Key_Down);
        QTest::keyClick(window, Qt::Key_Up);
        QTest::keyClick(window, Qt::Key_Down);
        QCOMPARE(session->fileName(), "2.jpg");
        QTRY_VERIFY(!turn->isVisible() && !session->busy());

        // The names under the filmstrip do the same as the keys.
        click("pairRaw");
        QCOMPARE(session->fileName(), "2.dng");
        click("pairRaw");
        QCOMPARE(session->fileName(), "2.dng");
        click("pairOther");
        QCOMPARE(session->fileName(), "2.jpg");
        QTRY_VERIFY(!session->busy() && !turn->isVisible());

        // Zoomed in, the keys move the photo.
        QTest::keyClick(window, Qt::Key_1);
        QTest::keyClick(window, Qt::Key_Plus);
        QTest::keyClick(window, Qt::Key_Plus);
        QTRY_VERIFY(window->property("zoomed").toBool());
        QTest::keyClick(window, Qt::Key_Up);
        QCOMPARE(session->fileName(), "2.jpg");
        QTest::keyClick(window, Qt::Key_0);

        QTest::keyClick(window, Qt::Key_G);
        QTest::keyClick(window, Qt::Key_Up);
        QCOMPARE(session->fileName(), "2.jpg");
        auto *words = visualItem(window->contentItem(), "gridPairWords");
        QVERIFY(words);
        auto *name = visualItem(words, "pairRaw");
        QVERIFY(QQuickTest::qWaitForPolish(window));
        QTest::mouseClick(window, Qt::LeftButton, {}, name->mapToScene(name->boundingRect().center()).toPoint());
        QCOMPARE(session->fileName(), "2.dng");
        QVERIFY(window->property("grid").toBool() && !turn->isVisible());
        QTest::keyClick(window, Qt::Key_G);

        // A photo alone has neither names nor an edge.
        QTest::keyClick(window, Qt::Key_Right);
        QCOMPARE(session->fileName(), "3.jpg");
        QTRY_VERIFY(!visualItem(window->contentItem(), "pairWords"));
        QTest::keyClick(window, Qt::Key_Up);
        QCOMPARE(session->fileName(), "3.jpg");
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

    void closedPreferencesStayStill()
    {
        // Laying out the hidden Preferences again for every photo once made browsing 60 times slower.
        const auto path = dir.filePath("still.jpg");
        QVERIFY(replaceFile(path, first));
        open(path);
        auto *settings = window->findChild<QObject *>("settings");
        QVERIFY(settings);
        QVERIFY(settings->property("area").toRectF().isEmpty());
        QVERIFY(QMetaObject::invokeMethod(window, "showSettings"));
        QTRY_VERIFY(settings->property("opened").toBool());
        QVERIFY(!settings->property("area").toRectF().isEmpty());
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(settings->property("area").toRectF().isEmpty());
    }

    void photoInfo()
    {
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        for (const auto name : {"1.jpg", "2.jpg"})
            QVERIFY(replaceFile(folder.filePath(name), first));
        QImage tall(2000, 3000, QImage::Format_RGB32);
        tall.fill(Qt::darkCyan);
        QVERIFY(tall.save(folder.filePath("3.jpg")));
        open(folder.filePath("1.jpg"));
        QTRY_COMPARE(session->count(), 3);
        // The opening screen has a viewport of its own.
        const auto views = window->findChildren<Viewport *>();
        const auto found = std::ranges::find(views, session->imageSize(), &Viewport::source);
        auto *view = found == views.end() ? nullptr : *found;
        auto *info = window->findChild<QQuickItem *>("photoInfo");
        const auto *name = window->findChild<QQuickItem *>("infoName");
        const auto *film = window->findChild<QQuickItem *>("filmstrip");
        QVERIFY(view && info && name && film);
        const auto strip = [film] { return qRound(film->mapToScene({film->width() / 2, 0}).x()); };
        desktop.reset(); // Lets the window take a size of its own.
        window->setGeometry({{}, QSize(1200, 800)});
        QTRY_COMPARE(view->surface(), QSize(1200, 800));
        QCOMPARE(strip(), 600);
        const auto place = view->center();
        QTest::keyClick(window, Qt::Key_I);
        QTRY_VERIFY(info->isVisible() && info->isEnabled());
        // Photo and filmstrip go left together, whatever the photo's shape.
        const auto beside = view->center();
        const int line = qRound(beside.x());
        QVERIFY(line < 500);
        QTRY_VERIFY(qAbs(strip() - line) <= 1);
        // The photo's right edge stays clear of its details.
        QVERIFY(view->center().x() + view->source().width() * view->scale() / 2 < info->x());
        QCOMPARE(info->height(), 800.);
        QTRY_COMPARE(name->property("words").toString(), "1");
        // The details follow the photo.
        QTest::keyClick(window, Qt::Key_Right);
        QTRY_COMPARE(name->property("words").toString(), "2");
        QVERIFY(window->property("infoShown").toBool());
        // Browsing moves nothing off the line. A tall photo is laid on the wide one from the right.
        const auto *photo = window->findChild<QQuickItem *>("mainPhoto");
        const auto *last = window->findChild<QQuickItem *>("lastPhoto");
        QVERIFY(photo && last && !last->isVisible()); // The first two are both wide.
        const auto center = [photo] { return photo->x() + photo->width() / 2; };
        QTest::qWait(300); // Calm browsing, not a rush.
        const QSizeF wide = photo->size();
        QTest::keyClick(window, Qt::Key_Right);
        QVERIFY(last->isVisible());
        QCOMPARE(last->size(), wide);
        QTRY_COMPARE(view->source(), QSize(2000, 3000));
        QVERIFY(last->isVisible() && center() > beside.x());
        QCOMPARE(photo->size(), QSizeF(2000, 3000) * view->scale());
        QCOMPARE(view->center(), beside);
        QVERIFY(qAbs(strip() - line) <= 1);
        QTRY_VERIFY(!last->isVisible());
        QCOMPARE(photo->opacity(), 1.);
        QCOMPARE(center(), beside.x());
        // A rush changes the photo at once.
        QTest::keyClick(window, Qt::Key_Left);
        QTest::keyClick(window, Qt::Key_Right);
        QVERIFY(!last->isVisible());
        QTRY_COMPARE(view->source(), QSize(2000, 3000));
        QVERIFY(!last->isVisible());
        QCOMPARE(center(), beside.x());
        // Back, it comes from the left.
        QTest::qWait(300);
        QTest::keyClick(window, Qt::Key_Left);
        QTRY_VERIFY(last->isVisible() && photo->width() > 0);
        QVERIFY(center() < beside.x());
        QTRY_COMPARE(name->property("words").toString(), "2");
        // Only Esc and × close the viewer, not a click on the details or beside the photo.
        QSignalSpy close(session.get(), &ViewerSession::closeRequested);
        QTest::mouseClick(window, Qt::LeftButton, {}, info->mapToScene({40, info->height() - 4}).toPoint());
        QTest::mouseClick(window, Qt::LeftButton, {}, {4, window->height() / 2});
        QCOMPARE(close.count(), 0);
        window->grabWindow(); // New lines take their places with the next frame.
        click("infoClose");
        QVERIFY(!window->property("infoShown").toBool());
        QCOMPARE(view->center(), place);
        QTRY_VERIFY(!info->isVisible());
        QTRY_COMPARE(strip(), 600);
        QTest::keyClick(window, Qt::Key_I);
        QTest::keyClick(window, Qt::Key_I);
        QVERIFY(!window->property("infoShown").toBool());
        // A small window shows them below the photo.
        QTest::keyClick(window, Qt::Key_I);
        window->resize(600, 800);
        QTRY_VERIFY(window->property("infoBelow").toBool());
        QTRY_VERIFY(view->center().y() + view->source().height() * view->scale() / 2 < info->y());
    }

    void cameraDraws()
    {
        const auto art = [](const QString &drawing, const QString &name) {
            const auto read = Imaging::cameraArt(drawing);
            return QVariantMap{{"maker", "Sony"}, {"name", name}, {"bounds", read.bounds},
                               {"lines", QStringList(read.lines.begin(), read.lines.end())}};
        };
        const auto first = art("sony/a7-iv", "A7 IV"), other = art("sony/zv-e10", "ZV-E10");
        QQmlComponent component(engine.get(), QUrl::fromLocalFile(
                                                  QStringLiteral(SAMPLE_DIR "/../../src/ui/CameraDrawing.qml")));
        std::unique_ptr<QObject> made(component.createWithInitialProperties({{"art", first}}));
        auto *drawing = qobject_cast<QQuickItem *>(made.get());
        QVERIFY2(drawing, qPrintable(component.errorString()));
        drawing->setParentItem(window->contentItem());
        auto *drawn = drawing->findChild<QQuickItem *>("cameraDrawn");
        auto *gone = drawing->findChild<QQuickItem *>("cameraGone");
        QVERIFY(drawn && gone);
        QCOMPARE(drawing->implicitWidth(), 180.);
        // A new camera draws itself.
        QVERIFY(drawn->property("progress").toReal() < 1);
        QVERIFY(!gone->isVisible());
        QTRY_COMPARE(drawn->property("progress").toReal(), 1.);
        // It keeps its proportions, inside the item.
        const auto box = first.value("bounds").toRectF();
        const auto shown = drawn->mapRectToItem(drawing, box);
        QVERIFY(QRectF(-.5, -.5, 181, 151).contains(shown));
        QVERIFY(qAbs(shown.width() / shown.height() - box.width() / box.height()) < .001);
        QVERIFY(qAbs(shown.width() - 180) < .5 || qAbs(shown.height() - 150) < .5);
        // The same camera never draws again, whatever else the photo changed.
        drawing->setProperty("art", art("sony/a7-iv", "A7 IV"));
        QCOMPARE(drawn->property("progress").toReal(), 1.);
        QVERIFY(!gone->isVisible());
        // Another draws itself while the last one fades.
        drawing->setProperty("art", other);
        QVERIFY(drawn->property("progress").toReal() < 1);
        QVERIFY(gone->isVisible());
        QCOMPARE(gone->property("art").toMap().value("name").toString(), "A7 IV");
        QTRY_VERIFY(!gone->isVisible());
        QTRY_COMPARE(drawn->property("progress").toReal(), 1.);
        // In a rush and with reduced motion it is there at once.
        drawing->setProperty("animate", false);
        drawing->setProperty("art", first);
        QCOMPARE(drawn->property("progress").toReal(), 1.);
        QCOMPARE(drawn->opacity(), 1.);
        QVERIFY(!gone->isVisible());
        // A camera without a drawing leaves nothing.
        drawing->setProperty("art", QVariantMap{{"maker", "Apple"}, {"name", "iPhone"}, {"lines", QStringList()}});
        QVERIFY(!drawn->isVisible() && !gone->isVisible());
    }

    void photoInfoColors()
    {
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        QVERIFY(replaceFile(folder.filePath("1.jpg"), first));
        QVERIFY(replaceFile(folder.filePath("2.jpg"), second));
        QVERIFY(replaceFile(folder.filePath("3.jpg"), first));
        open(folder.filePath("1.jpg"));
        QTRY_COMPARE(session->count(), 3);
        auto *colors = window->findChild<QQuickItem *>("infoColors");
        const auto *soft = window->findChild<QQuickItem *>("softPhoto");
        const auto *before = window->findChild<QQuickItem *>("softLast");
        QVERIFY(colors && soft && before);
        const auto source = [](const QQuickItem *item) { return item->property("source").toUrl().toString(); };
        const auto ready = [soft] { return soft->property("status").toInt() == 1; };
        QVERIFY(!colors->isVisible() && source(soft).isEmpty());
        QTest::keyClick(window, Qt::Key_I);
        QTRY_VERIFY(ready() && colors->opacity() == 1);
        QVERIFY(source(soft).contains("thumbnails/soft/"));
        QCOMPARE(colors->size(), QSizeF(window->size()));
        const auto firstColors = source(soft);
        // The next photo's colors cross over the last one's.
        QTest::qWait(300);
        QTest::keyClick(window, Qt::Key_Right);
        QTRY_VERIFY(source(soft) != firstColors && soft->opacity() > 0 && soft->opacity() < 1);
        QVERIFY(before->isVisible());
        QCOMPARE(source(before), firstColors);
        QTRY_COMPARE(soft->opacity(), 1.);
        QVERIFY(!before->isVisible());
        // In a rush they change at once.
        QTest::qWait(300);
        const auto calm = source(soft);
        QTest::keyClick(window, Qt::Key_Right);
        QTRY_VERIFY(source(soft) != calm && ready());
        QTest::keyClick(window, Qt::Key_Left); // Before the pace of calm browsing is over.
        QTRY_COMPARE(source(soft), calm);
        QCOMPARE(soft->opacity(), 1.);
        QVERIFY(!before->isVisible());
        // Preferences moves the photo aside without them.
        QVERIFY(QMetaObject::invokeMethod(window, "showSettings"));
        QTRY_VERIFY(!colors->isVisible());
        QVERIFY(source(soft).isEmpty());
    }

    void infoStates_data()
    {
        QTest::addColumn<QString>("details");
        QTest::addColumn<QVariantMap>("camera");
        QTest::addColumn<QPointF>("place");
        QTest::addColumn<bool>("drawn");
        QTest::addColumn<QString>("name");
        QTest::addColumn<QRectF>("map");
        QTest::addColumn<int>("rule"); // 0 for none.
        QTest::addColumn<int>("dot");
        const QString file = "\nPixels  8192 × 4884\nSize  42.6 MB", taken = "\nTaken  14 Sep 2025, 18:42",
                      canon = "\nMaker  Canon\nCamera  Canon EOS R5\nLens  RF24-105mm F4 L IS USM",
                      phone = "\nCamera  iPhone 16 Pro\nLens  Telephoto 15.66mm f/2.8",
                      settings = "\nShutter  1/320 s\nAperture  F5.6\nISO  100", gps = "\nGPS  57.6282 N, 6.2905 W";
        const auto r5 = camera("Canon", "EOS R5", "canon/eos-r5"), iphone = camera({}, "iPhone 16 Pro");
        const QPointF skye(-6.2905, 57.6282);
        const QRectF below(0, 410, 360, 410), whole(0, 104, 360, 716);
        QTest::newRow("camera and place") << taken + file + canon + settings + gps << r5 << skye << true
                                          << "Canon\nEOS R5" << below << 296 << 634;
        QTest::newRow("camera") << taken + file + canon + settings << r5 << QPointF() << true
                                << "Canon\nEOS R5" << QRectF() << 296 << 0;
        QTest::newRow("phone and place") << taken + file + phone + settings + gps << iphone << skye << false
                                         << "iPhone\n16 Pro" << below << 296 << 634;
        QTest::newRow("phone") << taken + file + phone + settings << iphone << QPointF() << false
                               << "iPhone\n16 Pro" << QRectF() << 296 << 0;
        QTest::newRow("place") << taken + file + gps << QVariantMap() << skye << false << "" << whole << 0 << 490;
        QTest::newRow("neither") << taken + file << QVariantMap() << QPointF() << false << "" << QRectF() << 502 << 0;
    }

    void infoStates()
    {
        QFETCH(QString, details);
        QFETCH(QVariantMap, camera);
        QFETCH(QPointF, place);
        QFETCH(bool, drawn);
        QFETCH(QString, name);
        QFETCH(QRectF, map);
        QFETCH(int, rule);
        QFETCH(int, dot);
        auto *info = openInfo(QStringLiteral(SAMPLE_DIR "/IMG_2843.jpg"), {1440, 980});
        QVERIFY(info);
        const QString region = place.isNull() ? "" : "Highland, Scotland";
        tell(info, "IMG_2841.jpg" + details, camera, place, region);
        QTRY_COMPARE(said(info, "infoName"), "IMG_2841");
        QCOMPARE(info->property("mapArea").toRectF(), map);
        QCOMPARE(QRectF(info->position(), info->size()), QRectF(1037, 0, 360, 980));
        QCOMPARE(visualItem(visualItem(info, "infoDrawing"), "cameraDrawn") != nullptr, drawn);
        QCOMPARE(said(info, "infoCamera"), name);
        const bool bare = camera.isEmpty() && place.isNull(), settings = !camera.isEmpty();
        // The close button's cross is 16 high.
        QCOMPARE(visualItem(info, "infoClose")->mapToItem(info, QPointF(0, 18)).y(), 86.);
        auto *line = visualItem(info, "infoRule");
        QCOMPARE(line ? qRound(line->mapToItem(info, QPointF()).y()) : 0, rule);
        // The capitals of the 10 px labels are 7 high, and 24 from the line.
        if (rule) {
            QCOMPARE(letters(info, bare ? "infoPIXELS" : "infoSHUTTER", "label") - 7 - rule, 24.);
            QCOMPARE(letters(info, bare ? "infoPIXELS" : "infoSHUTTER", "figure") - rule, 70.);
        }
        QCOMPARE(visualItem(info, "infoSHUTTER") != nullptr, settings);
        auto *point = visualItem(info, "infoDot");
        QCOMPARE(point ? point->mapToItem(info, QPointF(9, 9)) : QPointF(), dot ? QPointF(153, dot) : QPointF());
        auto *foot = visualItem(info, "infoFootRule");
        QCOMPARE(foot != nullptr, !bare);
        if (foot) {
            QCOMPARE(foot->mapToItem(info, QPointF()).y(), 980. - 83);
            QCOMPARE(said(info, "infoTAKEN", "label"), "14 SEP 2025");
            QCOMPARE(said(info, "infoTAKEN", "figure"), "18:42");
            auto *file = visualItem(info, "infoFile");
            QCOMPARE(said(file, "infoPIXELS", "figure"), QString::fromUtf8("8192 × 4884"));
            QCOMPARE(said(file, "infoSIZE", "label"), "JPG");
            QVERIFY(qAbs(letters(info, "infoTAKEN", "label") - 9 - (980 - 141)) <= 1);
            QCOMPARE(letters(info, "infoTAKEN", "figure"), 980. - 83 - 24);
            // The capitals of the name are 25.5 high.
            QCOMPARE(letters(info, "infoName"), 980. - 83 + 24 + 26);
            int x = 0;
            for (const auto *each : {"infoTAKEN", "infoPIXELS", "infoSIZE"}) {
                QCOMPARE(visualItem(file, each)->mapToItem(info, QPointF()).x(), x);
                x += 120;
            }
        } else {
            QCOMPARE(said(info, "infoDate"), "14 Sep 2025, 18:42");
            QCOMPARE(visualItem(info, "infoSIZE")->mapToItem(info, QPointF()).x(), 240.);
        }
        if (settings) {
            QCOMPARE(said(info, "infoSHUTTER", "figure"), "1/320");
            QCOMPARE(said(info, "infoAPERTURE", "figure"), "f/5.6");
        }
        // Region and coordinates stand on the right end of the lines, as high as the letters around them.
        auto *gps = visualItem(info, "infoGPS"), *land = visualItem(info, "infoRegion");
        QCOMPARE(gps != nullptr, !place.isNull());
        if (gps) {
            QCOMPARE(said(info, "infoRegion"), "HIGHLAND, SCOTLAND");
            const auto start = land->mapToItem(info, {0, land->baselineOffset()}),
                       end = gps->mapToItem(info, {gps->width() - 1.5, gps->baselineOffset()});
            QCOMPARE(start.toPoint(), QPoint(360, 873));
            QCOMPARE(end.toPoint(), QPoint(360, settings ? 320 : 118));
        }
        if (qEnvironmentVariableIsSet("SHOTVIEW_CAPTURE")) {
            const auto picture = QString("info-%1%2.png").arg(QTest::currentDataTag());
            QTest::qWait(900);
            QVERIFY(window->grabWindow().save(picture.arg("").replace(' ', '-')));
            if (gps) { // Until the region is known.
                info->setProperty("region", "");
                QTest::qWait(300);
                QVERIFY(window->grabWindow().save(picture.arg(" without region").replace(' ', '-')));
            }
        }
    }

    void infoSmall_data()
    {
        QTest::addColumn<QSize>("size");
        for (const auto size : {QSize(1080, 700), QSize(600, 800), QSize(1080, 500), QSize(440, 800), QSize(900, 620),
                                QSize(440, 500), QSize(440, 340)})
            QTest::addRow("%d x %d", size.width(), size.height()) << size;
    }

    void infoSmall()
    {
        QFETCH(QSize, size);
        auto *info = openInfo(QStringLiteral(SAMPLE_DIR "/IMG_2841.jpg"), size);
        QVERIFY(info);
        const auto r5 = camera("Canon", "EOS R5", "canon/eos-r5"), iphone = camera({}, "iPhone 16 Pro");
        const QPointF skye(-6.2905, 57.6282);
        const QString file = "\nTaken  14 Sep 2025, 18:42\nPixels  8192 × 4884\nSize  42.6 MB",
                      known = file + "\nCamera  Canon EOS R5\nLens  RF24-105mm F4 L IS USM"
                                     "\nShutter  1/320 s\nAperture  F5.6\nISO  100";
        const QString gps = "\nGPS  57.6282 N, 6.2905 W";
        struct State {
            const char *name;
            QString details;
            QVariantMap camera;
            QPointF place;
        };
        const QString wild = QString(200, 'W') + ".jpeg" + "\nTaken  14 Sep 2025, 18:42\nPixels  14204 × 10652\nSize  142.6 MB"
                             + "\nLens  " + QString(300, 'W')
                             + "\nShutter  1/16000 s\nAperture  F22\nISO  102400" + gps;
        for (const auto &state : {State{"camera-and-place", "IMG_2841.jpg" + known + gps, r5, skye},
                                  State{"phone-and-place", "IMG_2841.jpg" + known + gps, iphone, skye},
                                  State{"place", "IMG_2841.jpg" + file + gps, {}, skye},
                                  State{"camera", "IMG_2841.jpg" + known, r5, {}},
                                  State{"phone", "IMG_2841.jpg" + known, iphone, {}},
                                  State{"neither", "IMG_2841.jpg" + file, {}, {}},
                                  State{"wild", wild, camera("Olympus", "OM-D E-M1 Mark III", "canon/eos-r5"), skye},
                                  State{"wild-words", wild, camera("Olympus", "OM-D E-M1 Mark III"), {}},
                                  State{"long-name", QString(120, 'W') + ".jpg" + file, {}, {}},
                                  State{"long-chinese-name", QString(120, QChar(0x590f)) + ".jpg" + file, {}, {}},
                                  State{"long-words", QString("Summerholidays ").repeated(8) + "x.jpg" + file, {}, {}}}) {
            tell(info, state.details, state.camera, state.place, state.place.isNull() ? "" : "Highland, Scotland");
            QTest::qWait(250);
            QVERIFY(!window->grabWindow().isNull());
            auto *page = visualItem(info, "infoPage");
            const bool scrolls = page->height() > info->height();
            const auto map = info->property("mapArea").toRectF();
            if (state.place.isNull())
                QVERIFY2(map.isEmpty(), state.name);
            else if (size == QSize(1080, 700) || size == QSize(600, 800))
                QVERIFY2(map.width() >= 200 && map.height() >= 160, state.name);
            else if (size.height() == 500 && scrolls)
                QVERIFY2(map.isEmpty(), state.name);
            // Region and coordinates need their length, also where the window is lower than they are.
            QCOMPARE(scrolls, size.height() == 340 || (size.height() == 500 && !state.place.isNull() && !QByteArray(state.name).startsWith("place")));
            const auto all = texts(page, page);
            QVERIFY(all.size() > 4);
            const QRectF room(-3, 0, page->width() + 6, page->height());
            if (QByteArray(state.name).startsWith("long")) {
                // The name starts below the close button and says that it goes on.
                const auto *close = visualItem(info, "infoClose");
                QVERIFY2(visualItem(info, "infoName")->mapToItem(page, QPointF(0, 0)).y() > close->y() + 20, state.name);
                if (size.height() == 340 || (size.width() == 440 && QByteArray(state.name) != "long-words"))
                    QVERIFY2(said(info, "infoName").endsWith(QChar(0x2026)), state.name);
            }
            for (qsizetype i = 0; i < all.size(); ++i) {
                QVERIFY2(room.contains(all[i].second), qPrintable(state.name + (" " + all[i].first)));
                for (qsizetype j = 0; j < i; ++j)
                    QVERIFY2(!all[i].second.adjusted(1, 1, -1, -1).intersects(all[j].second),
                             qPrintable(state.name + (" " + all[i].first) + " | " + all[j].first));
            }
            if (qEnvironmentVariableIsSet("SHOTVIEW_CAPTURE")) {
                QTest::qWait(700);
                QVERIFY(window->grabWindow().save(
                    QString("info-%1x%2-%3.png").arg(size.width()).arg(size.height()).arg(state.name)));
            }
        }
    }

    void infoLeavesOut()
    {
        auto *info = openInfo(QStringLiteral(SAMPLE_DIR "/IMG_2841.jpg"), {1440, 980});
        QVERIFY(info);
        const auto x = [&](const char *name) { return visualItem(info, name)->mapToItem(info, QPointF()).x(); };
        // A missing value leaves no gap. Without the camera's date, the row starts with the pixels.
        tell(info, "scan\nModified  1 Jan 2027, 10:00\nPixels  40 × 30\nSize  1,2 kB\nCamera  Pixel 8\nAperture  F2.8\nISO  50",
             camera("Google", "Pixel 8"));
        QTRY_COMPARE(said(info, "infoName"), "scan");
        QVERIFY(!visualItem(info, "infoTAKEN") && !visualItem(info, "infoSHUTTER") && !visualItem(info, "infoLENS"));
        QCOMPARE(x("infoPIXELS"), 0.);
        QCOMPARE(x("infoAPERTURE"), 0.);
        QCOMPARE(x("infoISO"), 120.);
        // No extension, no format.
        QCOMPARE(said(info, "infoSIZE", "label"), "SIZE");
        QCOMPARE(said(info, "infoCamera"), "Google\nPixel 8");
        // Where only the file is known, the date says when it was changed.
        tell(info, "scan.png\nModified  1 Jan 2027, 10:00\nPixels  40 × 30\nSize  1.2 kB");
        QTRY_COMPARE(said(info, "infoDate"), "Modified 1 Jan 2027, 10:00");
        QCOMPARE(said(info, "infoSIZE", "label"), "PNG");
        // Settings without a camera's name still show.
        tell(info, "scan.png\nPixels  40 × 30\nISO  50\nGPS  1.0000 N, 1.0000 E", {}, {1, 1});
        QTRY_COMPARE(said(info, "infoISO", "figure"), "50");
        QVERIFY(!visualItem(info, "infoRule"));
        QCOMPARE(letters(info, "infoISO", "label") - 7, 118.);
        // Names are cut only below 18 px, and read whole. Nothing in them is taken for a style.
        const QString name = QString::fromUtf8("<b>夏&amp; עברית</b>") + QString(90, 'm');
        tell(info, name + ".heic\nPixels  40 × 30", camera("Google", "Pixel 8"));
        QTRY_VERIFY(said(info, "infoName").startsWith(QString::fromUtf8("<b>夏&amp;")));
        auto *shown = visualItem(info, "infoName");
        QCOMPARE(shown->property("font").value<QFont>().pixelSize(), 18);
        QVERIFY(shown->property("words").toString().endsWith(QChar(0x2026)) && shown->width() <= 363);
        QCOMPARE(QAccessible::queryAccessibleInterface(shown)->text(QAccessible::Name), name + ".heic");
    }

    void infoReadsInOrder()
    {
        const auto cleanup = qScopeGuard([] { QGuiApplication::clipboard()->clear(); });
        auto *info = openInfo(QStringLiteral(SAMPLE_DIR "/IMG_2841.jpg"), {1440, 980});
        QVERIFY(info);
        tell(info, "IMG_2841.jpg\nTaken  14 Sep 2025, 18:42\nPixels  8192 × 4884\nSize  42.6 MB\nLens  RF24-105mm"
                   "\nShutter  1/320 s\nAperture  F5.6\nISO  100\nGPS  57.6282 N, 6.2905 W",
             camera("Canon", "EOS R5", "canon/eos-r5"), {-6.2905, 57.6282}, "Highland, Scotland");
        QTRY_COMPARE(said(info, "infoCamera"), "Canon\nEOS R5");
        QTest::qWait(250); // Brightening sets the text anew.
        visualItem(info, "infoClose")->forceActiveFocus(Qt::TabFocusReason);
        QStringList read;
        for (int i = 0; i < 10; ++i) {
            QTest::keyClick(window, Qt::Key_Tab);
            auto *at = window->activeFocusItem();
            QVERIFY(at && info->isAncestorOf(at));
            QVERIFY2(!at->property("selectedText").toString().isEmpty(), qPrintable(at->objectName() + read.join('|')));
            read << QAccessible::queryAccessibleInterface(at)->text(QAccessible::Name);
        }
        QCOMPARE(read, QStringList({"Canon EOS R5", "LENS RF24-105mm", "SHUTTER 1/320", "APERTURE f/5.6", "ISO 100",
                                    "Place Highland, Scotland 57.6282 N, 6.2905 W", "14 SEP 2025 18:42",
                                    QString::fromUtf8("PIXELS 8192 × 4884"), "JPG 42.6 MB", "IMG_2841.jpg"}));
        // A value is copied as plain text, and browsing still works from it.
        QTest::keySequence(window, QKeySequence::Copy);
        QCOMPARE(QGuiApplication::clipboard()->text(), "IMG_2841");
        QVERIFY(!QGuiApplication::clipboard()->mimeData()->html().contains("color"));
        // Pointing selects too.
        auto *iso = visualItem(visualItem(info, "infoISO"), "figure");
        const auto at = [&](double x) { return iso->mapToScene({x, iso->height() / 2}).toPoint(); };
        QTest::mousePress(window, Qt::LeftButton, {}, at(1));
        QTest::mouseMove(window, at(iso->width() / 2));
        QTest::mouseMove(window, at(iso->width() + 4));
        QTest::mouseRelease(window, Qt::LeftButton, {}, at(iso->width() + 4));
        QCOMPARE(iso->property("selectedText").toString(), "100");
    }

    void infoSelectsFromThePress()
    {
        auto *info = openInfo(QStringLiteral(SAMPLE_DIR "/IMG_2841.jpg"), {1440, 980});
        QVERIFY(info);
        tell(info, "IMG_2841.jpg\nPixels  40 × 30\nISO  102400", camera("Google", "Pixel 8"));
        QTRY_COMPARE(said(info, "infoISO", "figure"), "102400");
        QTest::qWait(250); // Brightening sets the text anew.
        auto *iso = visualItem(visualItem(info, "infoISO"), "figure");
        const auto at = [&](double part) { return iso->mapToScene({iso->width() * part, iso->height() / 2}).toPoint(); };
        for (int i = 0; i < 2; ++i) { // Without focus, then with it.
            QTest::mousePress(window, Qt::LeftButton, {}, at(.5));
            QTest::mouseMove(window, at(.8));
            QTest::mouseMove(window, at(1.1));
            QTest::mouseRelease(window, Qt::LeftButton, {}, at(1.1));
            QCOMPARE(iso->property("selectedText").toString(), "400");
            QTest::qWait(QGuiApplication::styleHints()->mouseDoubleClickInterval() + 50);
        }
        // Also while the next photo's value still brightens, which sets the text anew.
        info->setProperty("calm", true);
        tell(info, "IMG_2843.jpg\nPixels  40 × 30\nISO  409600", camera("Google", "Pixel 8"));
        QTRY_COMPARE(said(info, "infoISO", "figure"), "409600");
        QVERIFY(iso->property("light").toReal() < 1);
        QTest::mousePress(window, Qt::LeftButton, {}, at(.5));
        QTest::qWait(50);
        QTest::mouseMove(window, at(.8));
        QTest::mouseMove(window, at(1.1));
        QTest::mouseRelease(window, Qt::LeftButton, {}, at(1.1));
        QCOMPARE(iso->property("selectedText").toString(), "600");
        // What was pointed at isn't marked again with the next photo.
        tell(info, "IMG_2842.jpg\nPixels  40 × 30\nISO  200", camera("Google", "Pixel 8"));
        QTRY_COMPARE(said(info, "infoISO", "figure"), "200");
        QCOMPARE(iso->property("selectedText").toString(), "");
    }

    void infoKeepsTheKeyboard()
    {
        auto *info = openInfo(QStringLiteral(SAMPLE_DIR "/IMG_2841.jpg"), {1440, 980});
        QVERIFY(info);
        info->setProperty("calm", true);
        const auto pixel = camera("Google", "Pixel 8");
        tell(info, "a.jpg\nPixels  40 × 30\nISO  100", pixel);
        QTRY_COMPARE(said(info, "infoISO", "figure"), "100");
        QTest::qWait(250);
        auto *iso = visualItem(visualItem(info, "infoISO"), "figure");
        iso->forceActiveFocus(Qt::TabFocusReason);
        QCOMPARE(iso->property("selectedText").toString(), "100");
        // The mark stays while the next photo's value brightens, and after.
        tell(info, "b.jpg\nPixels  40 × 30\nISO  250", pixel);
        QTRY_COMPARE(said(info, "infoISO", "figure"), "250");
        QVERIFY(iso->property("light").toReal() < 1);
        QCOMPARE(iso->property("selectedText").toString(), "250");
        QTRY_COMPARE(iso->property("light").toReal(), 1.);
        QCOMPARE(iso->property("selectedText").toString(), "250");
        // Keys still work when the value with the focus is gone.
        for (const auto *details : {"c.jpg\nPixels  40 × 30\nAperture  F2", "d.jpg\nPixels  40 × 30"}) {
            tell(info, details);
            QTRY_COMPARE(said(info, "infoName"), QString(details).left(1));
            auto *stage = window->findChild<QQuickItem *>("photoStage");
            auto *at = window->activeFocusItem();
            QVERIFY(at && (at == stage || stage->isAncestorOf(at)));
            if (auto *aperture = visualItem(info, "infoAPERTURE"))
                visualItem(aperture, "figure")->forceActiveFocus(Qt::TabFocusReason);
        }
        QTest::keyClick(window, Qt::Key_I);
        QVERIFY(!window->property("infoShown").toBool());
    }

    void photoInfoKeepsItsPlaces()
    {
        auto *info = openInfo(QStringLiteral(SAMPLE_DIR "/IMG_2841.jpg"), {1440, 980});
        QVERIFY(info);
        info->setProperty("calm", true);
        const auto r5 = camera("Canon", "EOS R5", "canon/eos-r5"), z9 = camera("Nikon", "Z9", "nikon/z9");
        const QString gps = "\nGPS  57.6282 N, 6.2905 W";
        tell(info, "IMG_2845.jpg\nTaken  14 Sep 2025, 18:42\nSize  42.6 MB\nISO  100" + gps, r5, {-6.2905, 57.6282});
        QTRY_COMPARE(said(info, "infoName"), "IMG_2845");
        auto *name = visualItem(info, "infoName");
        const auto *iso = visualItem(visualItem(info, "infoISO"), "figure");
        const auto light = [](const QQuickItem *item) { return item->property("light").toReal(); };
        QVERIFY(light(name) < 1);
        // The camera draws itself after calm browsing.
        const auto *drawn = visualItem(visualItem(info, "infoDrawing"), "cameraDrawn");
        QVERIFY(drawn && drawn->property("progress").toReal() < 1);
        QTRY_COMPARE(light(name), 1.);
        const auto places = [&] {
            QList<QPointF> all;
            for (const auto *each : {"infoISO", "infoTAKEN", "infoSIZE", "infoName", "infoGPS", "infoDot", "infoClose"})
                all << visualItem(info, each)->mapToScene({});
            return all;
        };
        const auto before = places();
        QTest::qWait(250);
        // Another camera in the same state moves nothing. Only the last digit of the name brightens.
        tell(info, "IMG_2846.jpg\nTaken  14 Sep 2025, 18:42\nSize  42.6 MB\nISO  200" + gps, z9, {-6.2905, 57.6282});
        QTRY_COMPARE(said(info, "infoName"), "IMG_2846");
        QCOMPARE(name->property("fresh").value<QList<int>>(), QList<int>({7, 8}));
        QVERIFY(light(name) < 1);
        QCOMPARE(light(visualItem(visualItem(info, "infoTAKEN"), "figure")), 1.);
        QCOMPARE(places(), before);
        QTRY_COMPARE(light(name), 1.);
        QCOMPARE(light(iso), 1.);
        // Photos that rush past change the text less often and without movement. The last one stays.
        info->setProperty("calm", false);
        QTest::qWait(250);
        tell(info, "a.jpg");
        QTRY_COMPARE(said(info, "infoName"), "a");
        QVERIFY(!visualItem(info, "infoISO"));
        QCOMPARE(light(visualItem(info, "infoName")), 1.);
        for (const auto next : {"b.jpg", "c.jpg"}) {
            tell(info, next, r5);
            QCoreApplication::processEvents();
            QCOMPARE(said(info, "infoName"), "a");
        }
        QTRY_COMPARE(said(info, "infoName"), "c");
        QCOMPARE(light(visualItem(info, "infoName")), 1.);
        const auto *now = visualItem(visualItem(info, "infoDrawing"), "cameraDrawn");
        QVERIFY(now);
        QCOMPARE(now->property("progress").toReal(), 1.);
    }

    // Only the map comes and goes between photos.
    void cameraKeepsItsPlace()
    {
        auto *info = openInfo(QStringLiteral(SAMPLE_DIR "/IMG_2841.jpg"), {1440, 980});
        QVERIFY(info);
        const QString file = "IMG_2841.jpg\nTaken  14 Sep 2025, 18:42\nPixels  8192 × 4884\nSize  42.6 MB"
                             "\nLens  RF24-105mm F4 L IS USM\nShutter  1/320 s\nAperture  F5.6\nISO  100",
                      gps = "\nGPS  57.6282 N, 6.2905 W";
        for (const auto &size : {QSize(1440, 980), QSize(1080, 700), QSize(600, 800), QSize(440, 800)}) {
            window->resize(size);
            QTRY_COMPARE(window->size(), size);
            for (const auto &art : {camera("Canon", "EOS R5", "canon/eos-r5"), camera({}, "iPhone 16 Pro"),
                                    camera("Hasselblad", "Lunar Limited Edition")}) {
                const auto places = [&] {
                    QTest::qWait(150);
                    QList<QRectF> all;
                    for (const auto *each : {"infoDrawing", "infoCamera", "infoLENS", "infoRule", "infoSHUTTER", "infoISO",
                                             "infoTAKEN", "infoFootRule", "infoName"}) {
                        const auto *item = visualItem(info, each);
                        all << (item ? item->mapRectToScene(item->boundingRect()) : QRectF());
                    }
                    return all;
                };
                tell(info, file + gps, art, {-6.2905, 57.6282}, "Highland, Scotland");
                QTRY_VERIFY(visualItem(info, "infoGPS"));
                const auto mapped = places();
                session->setMaps(false);
                const auto hidden = places();
                session->setMaps(true);
                tell(info, file, art);
                QTRY_VERIFY(!visualItem(info, "infoGPS"));
                QCOMPARE(hidden, mapped);
                QCOMPARE(places(), mapped);
                QVERIFY(!mapped[1].isEmpty() && !mapped[4].isEmpty());
            }
        }
    }

    void photoInfoFromFiles()
    {
        QTemporaryDir folder;
        const GpsAngle north{{57, 1}, {37, 1}, {4152, 100}}, west{{6, 1}, {17, 1}, {258, 10}};
        QVERIFY(replaceFile(folder.filePath("1.jpg"), exifJpeg(north, "N", west, "W", "NIKON CORPORATION", "NIKON D850")));
        QVERIFY(replaceFile(folder.filePath("2.jpg"), exifJpeg(north, "N", west, "W", "Canon", "Canon EOS R5")));
        QVERIFY(replaceFile(folder.filePath("3.jpg"), exifJpeg({}, "", {}, "", "Apple", "iPhone 16 Pro")));
        QVERIFY(replaceFile(folder.filePath("4.jpg"), exifJpeg({}, "", {}, "", "Canon", "Canon EOS R5")));
        desktop.reset(); // Lets the window take a size of its own.
        window->setGeometry({{}, QSize(1440, 980)});
        open(folder.filePath("1.jpg"));
        QTRY_COMPARE(session->count(), 4);
        QTRY_VERIFY(session->details().contains("D850"));
        QTest::qWait(100);
        QTest::keyClick(window, Qt::Key_I);
        auto *info = window->findChild<QQuickItem *>("photoInfo");
        const auto drawn = [&](const char *name) {
            const auto *item = visualItem(visualItem(info, name), "cameraDrawn");
            return item ? item->property("progress").toReal() : -1;
        };
        QTRY_COMPARE(said(info, "infoCamera"), "Nikon\nD850");
        QCOMPARE(said(info, "infoGPS"), "57.6282 N, 6.2905 W");
        QCOMPARE(said(info, "infoRegion"), "HIGHLAND, SCOTLAND");
        // Opening shows the camera at once. After calm browsing the next one draws itself.
        QCOMPARE(drawn("infoDrawing"), 1.);
        QTest::qWait(350);
        QTest::keyClick(window, Qt::Key_Right);
        QTRY_COMPARE(said(info, "infoCamera"), "Canon\nEOS R5");
        QVERIFY(drawn("infoDrawing") < 1);
        QTRY_COMPARE(drawn("infoDrawing"), 1.);
        QTest::keyClick(window, Qt::Key_Right);
        QTRY_COMPARE(said(info, "infoCamera"), "iPhone\n16 Pro");
        QVERIFY(!visualItem(info, "infoGPS"));
        // In a rush it is there at once, also without a place.
        QTest::qWait(350);
        QTest::keyClick(window, Qt::Key_Left);
        QTest::keyClick(window, Qt::Key_Right);
        QTest::keyClick(window, Qt::Key_Right);
        QTRY_COMPARE(said(info, "infoCamera"), "Canon\nEOS R5");
        QCOMPARE(drawn("infoDrawing"), 1.);
    }

    void loadsByItself()
    {
        QTemporaryDir folder;
        const auto angle = [](double value) {
            return GpsAngle{{quint32(value), 1}, {0, 1}, {quint32((value - int(value)) * 3600 * 1000), 1000}};
        };
        QVERIFY(replaceFile(folder.filePath("1.jpg"), exifJpeg(angle(peak().y()), "N", angle(-peak().x()), "W", "Canon", "Canon EOS R5")));
        QVERIFY(replaceFile(folder.filePath("2.jpg"), exifJpeg({}, "", {}, "", "Canon", "Canon EOS R5")));
        TileServer server;
        const auto map = useMap(server);
        desktop.reset(); // Lets the window take a size of its own.
        window->setGeometry({{}, QSize(1440, 980)});
        open(folder.filePath("1.jpg"));
        QTRY_VERIFY(session->details().contains("GPS"));
        QTest::qWait(400);
        QCOMPARE(server.requests.size(), 0); // The panel is closed.
        QTest::keyClick(window, Qt::Key_I);
        auto *info = window->findChild<QQuickItem *>("photoInfo");
        QTRY_VERIFY(info->opacity() == 1 && visualItem(info, "infoDot"));
        // Until the map is there, only the point, the region and the coordinates show.
        QCOMPARE(map->state(), "waiting");
        QVERIFY(!visualItem(info, "placeMap") && !visualItem(info, "mapName") && !visualItem(info, "mapCross"));
        QVERIFY(visualItem(info, "infoRegion") && visualItem(info, "infoGPS"));
        const auto before = info->property("mapArea");
        QTRY_COMPARE(map->state(), "ready");
        QVERIFY(server.count("/week1/") > 0 && server.count("/land/") > 0);
        // It fades in, and nothing moves for it.
        auto *picture = info->findChild<QQuickItem *>("placeMap");
        QVERIFY(picture && picture->opacity() < 1);
        QTRY_COMPARE(picture->opacity(), 1.);
        QCOMPARE(info->property("mapArea"), before);
        // From where the photo's room ends to the window's edge, its point under the dot.
        QCOMPARE(picture->mapRectToScene(picture->boundingRect()), QRectF(1037 - 47, 410, 450, 410));
        QCOMPARE(map->frame(), QRectF(-200, -224, 450, 410));
        auto *name = visualItem(info, "mapName");
        QVERIFY(name);
        QCOMPARE(name->property("words").toString(), "Bioda Buidhe");
        QCOMPARE(name->mapToItem(info, QPointF()).x(), 153. + 14);
        QVERIFY(qAbs(letters(info, "mapName") - 655) < 1);
        QCOMPARE(QAccessible::queryAccessibleInterface(name)->text(QAccessible::Name),
                 "Map. Taken at Bioda Buidhe, Highland, Scotland.");
        // Closing and opening asks for nothing again.
        const auto asked = server.requests.size();
        QTest::keyClick(window, Qt::Key_I);
        QTRY_VERIFY(!info->isVisible());
        QTest::keyClick(window, Qt::Key_I);
        QTRY_VERIFY(visualItem(info, "mapName"));
        // Nor does a photo without a place.
        QTest::qWait(300);
        QTest::keyClick(window, Qt::Key_Right);
        QTRY_VERIFY(!visualItem(info, "infoDot"));
        QTRY_VERIFY(!visualItem(info, "placeMap") && !visualItem(info, "mapName"));
        QTest::qWait(400);
        QCOMPARE(server.requests.size(), asked);
    }

    void mapFollowsPhoto()
    {
        TileServer server;
        const auto map = useMap(server);
        auto *info = openInfo(QStringLiteral(SAMPLE_DIR "/IMG_2841.jpg"), {1440, 980});
        QVERIFY(info);
        const auto r5 = camera("Canon", "EOS R5", "canon/eos-r5");
        const auto go = [&](int photo, QPointF place) {
            tell(info, QString("%1.jpg\nCamera  EOS R5\nGPS  57.6282 N, 6.2905 W").arg(photo), r5, place, "Highland, Scotland");
        };
        // Ten photos in a rush, each from a place far from the last.
        for (int i = 0; i < 10; ++i) {
            go(i, peak(40 * i));
            QTest::qWait(100);
            QCOMPARE(server.requests.size(), 0);
        }
        QTRY_COMPARE(map->state(), "ready");
        QCOMPARE(server.count("/planet"), 1);
        QCOMPARE(server.count("/week1/14/"), 1);
        QCOMPARE(server.count(QString("/week1/14/%1/").arg(7905 + 360).toUtf8()), 1);
        // The same place a few steps further keeps the map.
        const auto picture = map->picture();
        const auto asked = server.requests.size();
        go(10, peak(360) + QPointF(.0001, 0));
        QTest::qWait(400);
        QCOMPARE(map->picture(), picture);
        QCOMPARE(map->state(), "ready");
        // The last map is gone while the next one is on its way.
        server.answer = [](const QByteArray &) { return std::optional(QByteArray()); }; // never
        go(11, peak(1000));
        QTRY_COMPARE(map->state(), "waiting");
        QTRY_VERIFY(!visualItem(info, "placeMap") && !visualItem(info, "mapName"));
        QTRY_VERIFY(server.requests.size() > asked);
        // An answer that comes late for it never shows.
        const auto sockets = server.findChildren<QTcpSocket *>();
        server.answer = {};
        go(12, peak(2000));
        QTRY_VERIFY(said(info, "infoName") == "12");
        for (auto *socket : sockets)
            socket->write(reply(tileType, peakTile()));
        QTest::qWait(150);
        QCOMPARE(map->state(), "waiting");
        QCOMPARE(map->picture(), picture);
        QTRY_COMPARE(map->state(), "ready");
        QVERIFY(server.count(QString("/week1/14/%1/").arg(7905 + 2000).toUtf8()) == 1);
        // Closing the details ends a fetch that waits.
        const auto last = server.requests.size();
        go(13, peak(3000));
        QTRY_COMPARE(map->state(), "waiting");
        QTest::keyClick(window, Qt::Key_I);
        QTRY_COMPARE(map->state(), "hidden");
        QTest::qWait(400);
        QCOMPARE(server.requests.size(), last);
    }

    void mapWithoutMovement_data()
    {
        QTest::addColumn<QByteArray>("without");
        QTest::newRow("reduced motion") << "animate"_ba;
        QTest::newRow("in a rush") << "calm"_ba;
    }

    void mapWithoutMovement()
    {
        QFETCH(QByteArray, without);
        TileServer server;
        const auto map = useMap(server);
        auto *info = openInfo(QStringLiteral(SAMPLE_DIR "/IMG_2841.jpg"), {1440, 980});
        QVERIFY(info);
        info->setProperty(without, false);
        auto *picture = info->findChild<QQuickItem *>("placeMap");
        QVERIFY(picture);
        // Every step of the map, and the picture it had.
        QList<std::pair<double, QString>> steps;
        QObject here; // ends the connection with the list
        connect(picture, &QQuickItem::opacityChanged, &here, [&] { steps.append({picture->opacity(), map->picture()}); });
        const auto go = [&](int photo, QPointF place) {
            tell(info, QString("%1.jpg\nCamera  EOS R5\nGPS  57.6282 N, 6.2905 W").arg(photo), camera("Canon", "EOS R5", "canon/eos-r5"),
                 place, "Highland, Scotland");
            return QTest::qWaitFor([&] { return said(info, "infoName") == QString::number(photo); });
        };
        QVERIFY(go(1, peak()));
        QTRY_COMPARE(picture->opacity(), 1.);
        const auto first = map->picture();
        QCOMPARE(steps.size(), 1);
        QVERIFY(go(2, {}));
        QTRY_COMPARE(picture->opacity(), 0.);
        QTest::qWait(100);
        QVERIFY(go(3, peak(50)));
        QTRY_COMPARE(picture->opacity(), 1.);
        // The first map never came back at the new place, not even for a moment.
        QVERIFY(map->picture() != first);
        QCOMPARE(steps, (QList<std::pair<double, QString>>{{1, first}, {0, first}, {1, map->picture()}}));
        // After a failure the map is there at once too.
        server.answer = [](const QByteArray &) {
            return std::optional("HTTP/1.1 500 Broken\r\nContent-Length: 0\r\n\r\n"_ba);
        };
        QVERIFY(go(4, peak(100)));
        QTRY_COMPARE(map->state(), "failed");
        if (without == "animate") {
            server.answer = {};
            steps.clear();
            map->retry();
            QTRY_COMPARE(map->state(), "ready");
            QVERIFY(!picture->property("opening").toBool());
            QCOMPARE(steps, (QList<std::pair<double, QString>>{{1, map->picture()}}));
        }
    }

    void mapFollowsWindow()
    {
        TileServer server;
        const auto map = useMap(server);
        auto *info = openInfo(QStringLiteral(SAMPLE_DIR "/IMG_2841.jpg"), {1440, 980});
        QVERIFY(info);
        tell(info, "1.jpg\nCamera  EOS R5\nGPS  57.6282 N, 6.2905 W", camera("Canon", "EOS R5", "canon/eos-r5"), peak(),
             "Highland, Scotland");
        QTRY_COMPARE(map->state(), "ready");
        const auto asked = server.requests.size();
        // A smaller window draws from what is here. Until it rests, the last map stays under the dot.
        auto picture = map->picture();
        window->resize(1440, 900);
        QTRY_COMPARE(info->height(), 900.);
        QCOMPARE(map->picture(), picture);
        QTRY_VERIFY(visualItem(info, "mapPicture"));
        auto *shown = visualItem(info, "mapPicture");
        auto *dot = visualItem(info, "infoDot");
        QVERIFY(shown && dot);
        const auto apart = [&] { return dot->mapToScene({9, 9}) - shown->mapToScene({}); };
        QCOMPARE(apart(), -map->frame().topLeft());
        QTRY_VERIFY(map->picture() != picture);
        QCOMPARE(map->frame().height(), info->property("mapArea").toRectF().height());
        QCOMPARE(apart(), -map->frame().topLeft());
        QCOMPARE(server.requests.size(), asked);
        // A much larger one needs more, and never goes blank.
        picture = map->picture();
        window->resize(1440, 1800);
        QTRY_VERIFY(server.requests.size() > asked);
        QCOMPARE(map->state(), "ready");
        QTRY_VERIFY(map->picture() != picture);
        QCOMPARE(map->frame().height(), info->property("mapArea").toRectF().height());
        // Below the photo it starts beside the words and the window cuts it.
        window->resize(600, 800);
        QTRY_COMPARE(map->frame().height(), 230.);
        QTRY_COMPARE(visualItem(info, "placeMap")->mapToScene({}).x(), 24. + 256);
        QCOMPARE(apart(), -map->frame().topLeft());
    }

    void mapFailed()
    {
        TileServer server;
        const auto broken = [](const QByteArray &) {
            return std::optional("HTTP/1.1 500 Broken\r\nContent-Length: 0\r\n\r\n"_ba);
        };
        server.answer = [](const QByteArray &) { return std::optional(QByteArray()); }; // never
        const auto map = useMap(server);
        auto *info = openInfo(QStringLiteral(SAMPLE_DIR "/IMG_2841.jpg"), {1440, 980});
        QVERIFY(info);
        const auto go = [&](int photo, QPointF place) {
            tell(info, QString("%1.jpg\nCamera  iPhone 16 Pro\nGPS  46.6943 N, 12.0854 E").arg(photo), camera({}, "iPhone 16 Pro"), place,
                 "South Tyrol, Italy");
        };
        go(1, peak());
        QTRY_VERIFY(server.requests.size() > 0);
        QTest::qWait(100);
        QCOMPARE(map->state(), "waiting");
        QVERIFY(!visualItem(info, "mapCross") && visualItem(info, "infoGPS"));
        server.answer = broken;
        go(2, peak(50));
        QTRY_COMPARE(map->state(), "failed");
        QTRY_VERIFY(visualItem(info, "mapCross"));
        auto *cross = visualItem(info, "mapCross");
        QTRY_COMPARE(cross->opacity(), 1.);
        QVERIFY(!visualItem(info, "infoGPS") && !visualItem(info, "infoRegion") && visualItem(info, "infoDot"));
        QCOMPARE(said(info, "mapLatitude"), "46.6943 N");
        QCOMPARE(said(info, "mapLongitude"), "12.0854 E");
        QCOMPARE(said(info, "mapRegion"), "SOUTH TYROL, ITALY");
        // The numbers stand 11 above and left of the lines, and start 14 from the point, which is at 153, 634.
        QCOMPARE(letters(info, "mapLatitude"), 623.);
        auto *level = visualItem(info, "mapLatitude"), *upright = visualItem(info, "mapLongitude");
        QCOMPARE(level->mapToItem(info, QPointF()).x(), 167.);
        QCOMPARE(upright->mapToItem(info, {0, upright->baselineOffset()}), QPointF(142, 620));
        for (const auto *number : {level, upright}) {
            const auto font = number->property("font").value<QFont>();
            QCOMPARE(font.pixelSize(), 26);
            QVERIFY(qAbs(font.letterSpacing() - 1.56) < .02);
#ifdef Q_OS_MACOS
            QCOMPARE(QFontInfo(font).styleName(), "Ultra Light");
#endif
        }
        auto *words = visualItem(info, "mapWords");
        QCOMPARE(words->property("text").toString(), "SHOW THE MAP");
        QCOMPARE(words->mapToItem(info, {0, words->baselineOffset()}), QPointF(167, 667));
        // Nothing else is said, and the button ends below the words' line.
        auto *again = visualItem(info, "mapAgain");
        const auto parts = again->findChildren<QQuickItem *>();
        QCOMPARE(std::ranges::count_if(parts, [](const auto *part) { return !part->property("text").toString().isEmpty(); }), 1);
        QCOMPARE(again->height(), 63.);
        QCOMPARE(QAccessible::queryAccessibleInterface(again)->text(QAccessible::Name), "Show the map");
        // A second failure keeps the cross, and the words keep the keyboard.
        auto asked = server.requests.size();
        click("mapAgain");
        QTRY_VERIFY(server.requests.size() > asked);
        QTest::qWait(150);
        QCOMPARE(map->state(), "failed");
        QCOMPARE(cross->opacity(), 1.);
        again->forceActiveFocus(Qt::TabFocusReason);
        // A key that is held down tries once.
        asked = server.requests.size();
        for (const auto key : {Qt::Key_Return, Qt::Key_Enter}) {
            QKeyEvent held(QEvent::KeyPress, key, {}, {}, true);
            QCoreApplication::sendEvent(window, &held);
        }
        QTest::qWait(150);
        QCOMPARE(server.requests.size(), asked);
        // Enter brings the map. It opens from the point, and the keyboard goes back to the photo.
        server.answer = {};
        QTest::keyClick(window, Qt::Key_Enter);
        QTRY_COMPARE(map->state(), "ready");
        auto *picture = visualItem(info, "placeMap");
        QVERIFY(picture);
        QCOMPARE(picture->opacity(), 1.);
        QVERIFY(picture->property("opening").toBool());
        QCOMPARE(window->activeFocusItem(), window->findChild<QQuickItem *>("photoStage"));
        QTRY_VERIFY(!picture->property("opening").toBool() && !visualItem(info, "mapCross"));
        QVERIFY(visualItem(info, "infoGPS") && visualItem(info, "mapPicture"));
        // The next photo tries by itself, also from the same place, and so does the network's return.
        server.answer = broken;
        go(3, peak(100));
        QTRY_COMPARE(map->state(), "failed");
        asked = server.requests.size();
        go(4, peak(100));
        QTRY_VERIFY(server.requests.size() > asked);
        QTest::qWait(150);
        QCOMPARE(map->state(), "failed");
        server.answer = {};
        map->networkChanged(QNetworkInformation::Reachability::Disconnected);
        QTest::qWait(300);
        QCOMPARE(map->state(), "failed");
        map->networkChanged(QNetworkInformation::Reachability::Online);
        QTRY_COMPARE(map->state(), "ready");
    }

    void failedMapHasRoom()
    {
        TileServer server;
        server.answer = [](const QByteArray &) {
            return std::optional("HTTP/1.1 500 Broken\r\nContent-Length: 0\r\n\r\n"_ba);
        };
        const auto map = useMap(server);
        auto *info = openInfo(QStringLiteral(SAMPLE_DIR "/IMG_2841.jpg"), {1440, 980});
        QVERIFY(info);
        int photo = 0;
        for (const auto &[size, most] : {std::pair(QSize(1440, 980), 26), {QSize(1080, 700), 20}, {QSize(600, 800), 20}}) {
            window->resize(size);
            QTRY_COMPARE(window->size(), size);
            for (const auto *gps : {"1.0000 N, 2.0000 E", "48.0000 N, 179.9999 W"}) {
                tell(info, QString("%1.jpg\nShutter  1/320 s\nGPS  %2").arg(++photo).arg(gps), camera({}, "iPhone 16 Pro"), peak(photo),
                     "South Tyrol, Italy");
                QTRY_VERIFY(visualItem(info, "mapLatitude") && said(info, "mapLongitude") == QString(gps).section(", ", 1));
                QVERIFY(QQuickTest::qWaitForPolish(window));
                auto *cross = visualItem(info, "mapCross");
                const auto room = [cross](const char *side) { return cross->property(side).toReal(); };
                const QRectF all(-13 - room("west"), -room("north"), 27 + room("west") + room("east"), room("north") + room("south"));
                const auto box = [&](const char *name) {
                    auto *item = visualItem(info, name);
                    return item->mapRectToItem(cross, QRectF(0, 0, item->property("contentWidth").toReal(), item->height()));
                };
                const auto level = box("mapLatitude"), other = box("mapLongitude");
                QVERIFY2(level.left() == 14 && level.right() <= all.right() + 1.6, gps);
                if (most == 26)
                    QVERIFY2(qAbs(other.bottom() + 14) < .01 && other.top() >= all.top(), gps);
                else
                    QVERIFY2(other.left() >= all.left() && qAbs(other.right() + 14) < 1.7, gps);
                const int letters = visualItem(info, "mapLongitude")->property("font").value<QFont>().pixelSize();
                QVERIFY2(letters <= most && letters >= 16, qPrintable(QString::number(letters)));
                if (gps[0] == '1')
                    QCOMPARE(letters, most);
            }
        }
    }

    void mapHidden()
    {
        TileServer server;
        const auto map = useMap(server);
        session->setMaps(false);
        auto *info = openInfo(QStringLiteral(SAMPLE_DIR "/IMG_2841.jpg"), {1440, 980});
        QVERIFY(info);
        const auto r5 = camera("Canon", "EOS R5", "canon/eos-r5");
        const QString file = "1.jpg\nTaken  14 Sep 2025, 18:42\nPixels  8192 × 4884\nSize  42.6 MB",
                      gps = "\nGPS  57.6282 N, 6.2905 W", settings = "\nShutter  1/320 s\nAperture  F5.6\nISO  100";
        for (const auto &size : {QSize(1440, 980), QSize(1080, 700), QSize(600, 800), QSize(1080, 500)}) {
            window->resize(size);
            QTRY_COMPARE(window->size(), size);
            for (const auto &[details, art] : {std::pair(file + settings + gps, r5), {file + settings + gps, camera({}, "iPhone 16 Pro")},
                                               {file + gps, QVariantMap()}}) {
                tell(info, details, art, peak(), "California, United States");
                QTest::qWait(300);
                QVERIFY(!window->grabWindow().isNull());
                QVERIFY(info->property("mapArea").toRectF().isEmpty());
                for (const auto *each : {"infoDot", "placeMap", "mapName", "mapCross"})
                    QVERIFY2(!visualItem(info, each), each);
                QCOMPARE(said(info, "infoGPS"), "57.6282 N, 6.2905 W");
                if (size.width() > 900)
                    QCOMPARE(said(info, "infoRegion"), "CALIFORNIA, UNITED STATES");
                auto *page = visualItem(info, "infoPage");
                const auto all = texts(page, page);
                for (qsizetype i = 0; i < all.size(); ++i) {
                    for (qsizetype j = 0; j < i; ++j)
                        QVERIFY2(!all[i].second.adjusted(1, 1, -1, -1).intersects(all[j].second),
                                 qPrintable(all[i].first + " | " + all[j].first));
                }
                if (qEnvironmentVariableIsSet("SHOTVIEW_CAPTURE")) {
                    QTest::qWait(600);
                    QVERIFY(window->grabWindow().save(QString("hidden-%1x%2-%3.png").arg(size.width()).arg(size.height())
                                                          .arg(art.value("name").toString().replace(' ', '-'))));
                }
            }
        }
        QCOMPARE(map->state(), "hidden");
        QCOMPARE(server.requests.size(), 0);
        // Shown again, it comes, and hiding ends it.
        server.answer = [](const QByteArray &) { return std::optional(QByteArray()); }; // never
        session->setMaps(true);
        window->resize(1440, 980);
        QTRY_VERIFY(server.requests.size() > 0);
        session->setMaps(false);
        QTRY_COMPARE(map->state(), "hidden");
        QTRY_VERIFY(std::ranges::all_of(server.findChildren<QTcpSocket *>(), [](const QTcpSocket *socket) {
            return socket->state() == QAbstractSocket::UnconnectedState;
        }));
    }

    void infoScrollsToTheKeyboard()
    {
        auto *info = openInfo(QStringLiteral(SAMPLE_DIR "/IMG_2841.jpg"), {1080, 500});
        QVERIFY(info);
        tell(info, "IMG_2841.jpg\nTaken  14 Sep 2025, 18:42\nPixels  8192 × 4884\nSize  42.6 MB\nLens  RF24-105mm"
                   "\nShutter  1/320 s\nAperture  F5.6\nISO  100\nGPS  57.6282 N, 6.2905 W",
             camera("Canon", "EOS R5", "canon/eos-r5"), {-6.2905, 57.6282}, "Highland, Scotland");
        QTRY_COMPARE(said(info, "infoCamera"), "Canon\nEOS R5");
        QVERIFY(visualItem(info, "infoPage")->height() > info->height());
        visualItem(info, "infoClose")->forceActiveFocus(Qt::TabFocusReason);
        for (int i = 0; i < 11; ++i) {
            QTest::keyClick(window, i < 10 ? Qt::Key_Tab : Qt::Key_Backtab);
            auto *at = window->activeFocusItem();
            QVERIFY(info->isAncestorOf(at));
            const auto box = [&] { return at->mapRectToItem(info, at->boundingRect()); };
            QTRY_VERIFY2(box().top() >= 0 && box().bottom() <= info->height(), qPrintable(at->objectName()));
        }
    }

    void aboutNamesTheSources()
    {
        // The app's own version, whatever it is.
        const auto before = QCoreApplication::applicationVersion();
        const auto reset = qScopeGuard([&] { QCoreApplication::setApplicationVersion(before); });
        QCoreApplication::setApplicationVersion("9.8.7");
        auto *panel = window->findChild<QObject *>("settings");
        auto *page = window->findChild<QQuickItem *>("settingsPage");
        panel->setProperty("animate", false);
        const auto last = panel->property("all").toList().size() - 1;
        const auto at = [&] { return panel->property("at").toInt(); };
        const auto focused = [&] { return window->activeFocusItem()->objectName(); };
        const auto close = [&] {
            QTest::keyClick(window, Qt::Key_Escape);
            QTRY_VERIFY(!window->property("modalOpen").toBool());
        };

        // Without a photo too. Every word stands on the page, and nothing else does.
        QVERIFY(QMetaObject::invokeMethod(window, "showAbout"));
        QTRY_VERIFY(panel->property("opened").toBool());
        QCOMPARE(at(), last);
        QStringList words;
        const std::function<void(QQuickItem *)> read = [&](QQuickItem *parent) {
            for (auto *child : parent->childItems()) {
                if (!child->isVisible())
                    continue;
                const auto text = child->property("text").toString();
                if (text.isEmpty())
                    read(child);
                else
                    words += text;
            }
        };
        read(page);
        words.sort();
        QStringList expected{"VERSION 9.8.7", "SHOTVIEW", "MAPS", "OpenFreeMap", QString::fromUtf8("© OpenMapTiles"),
                             QString::fromUtf8("© OpenStreetMap")};
        expected.sort();
        QCOMPARE(words, expected);
        close();

        // The menu opens this page again after another one was open.
        open(QStringLiteral(SAMPLE_DIR "/IMG_2841.jpg"));
        QVERIFY(QMetaObject::invokeMethod(window, "showSettings"));
        QTRY_VERIFY(panel->property("opened").toBool());
        QTest::keyClick(window, Qt::Key_Left);
        QCOMPARE(at(), last - 1);
        QVERIFY(visualItem(page, "shortcutKeys"));
        close();
#ifdef Q_OS_MACOS
        QObject *about = nullptr;
        for (auto *action : window->findChildren<QObject *>()) {
            if (action->inherits("QQuickAction") && action->property("text") == "About ShotView")
                about = action;
        }
        QVERIFY(about);
        QVERIFY(QMetaObject::invokeMethod(about, "trigger"));
#else
        QVERIFY(QMetaObject::invokeMethod(window, "showAbout"));
#endif
        QTRY_VERIFY(panel->property("opened").toBool());
        QCOMPARE(at(), last);

        // Each link opens once, by click, Return, Enter, Space or a screen reader.
        LinkCatcher links;
        const QList<QUrl> sources{QUrl("https://openfreemap.org/"), QUrl("https://openmaptiles.org/"),
                                  QUrl("https://www.openstreetmap.org/copyright")};
        for (int i = 0; i < 3; ++i)
            click(qPrintable(QString("aboutLink%1").arg(i)));
        QCOMPARE(links.opened, sources);
        links.opened.clear();
        QCOMPARE(focused(), "settingsPage");
        const Qt::Key keys[]{Qt::Key_Return, Qt::Key_Enter, Qt::Key_Space};
        for (int i = 0; i < 3; ++i) {
            QTest::keyClick(window, Qt::Key_Tab);
            QCOMPARE(focused(), QString("aboutLink%1").arg(i));
            QVERIFY(window->activeFocusItem()->property("visualFocus").toBool());
            QTest::keyClick(window, keys[i]);
        }
        QCOMPARE(links.opened, sources);
        links.opened.clear();
        QAccessible::setActive(true); // Buttons tell their text only to a screen reader that is there.
        const auto silent = qScopeGuard([] { QAccessible::setActive(false); });
        auto *spoken = QAccessible::queryAccessibleInterface(window->activeFocusItem());
        QVERIFY(spoken);
        QCOMPARE(spoken->role(), QAccessible::Link);
        QCOMPARE(spoken->text(QAccessible::Name), QString::fromUtf8("© OpenStreetMap"));
        spoken->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
        QCOMPARE(links.opened, sources.mid(2));

        // The arrows leave the page from a link as well, and ABOUT is the last one.
        QTest::keyClick(window, Qt::Key_Right);
        QCOMPARE(at(), last);
        visualItem(page, "aboutLink1")->forceActiveFocus(Qt::TabFocusReason);
        QTest::keyClick(window, Qt::Key_Left);
        QCOMPARE(at(), last - 1);
        QCOMPARE(focused(), "settingsPage");
        QTest::keyClick(window, Qt::Key_Right);
        QCOMPARE(at(), last);
        QTest::keyClick(window, Qt::Key_Left);
        const auto frame = QString("frame%1").arg(panel->property("groups").toList().size() - 1);
        click(qPrintable(frame));
        QCOMPARE(at(), last);

        // Neither this page nor another one opens with the keyboard on a link.
        visualItem(page, "aboutLink1")->forceActiveFocus(Qt::TabFocusReason);
        close();
        QVERIFY(QMetaObject::invokeMethod(window, "showShortcuts"));
        QTRY_VERIFY(panel->property("opened").toBool());
        QCOMPARE(at(), last - 1);
        QCOMPARE(focused(), "settingsPage");
        close();
    }

    void aboutFits()
    {
#ifdef Q_OS_MACOS
        auto *viewer = new FakeDefaultViewer(window); // For all six frames.
        window->setProperty("defaultViewer", QVariant::fromValue<QObject *>(viewer));
#endif
        QCoreApplication::setApplicationVersion("0.1.0");
        const auto reset = qScopeGuard([] { QCoreApplication::setApplicationVersion({}); });
        auto *panel = window->findChild<QObject *>("settings");
        auto *page = window->findChild<QQuickItem *>("settingsPage");
        panel->setProperty("animate", false);
        open(QStringLiteral(SAMPLE_DIR "/IMG_2841.jpg"));
        desktop.reset(); // Lets the window take a size of its own.
        const auto count = panel->property("groups").toList().size();
#ifdef Q_OS_MACOS
        QCOMPARE(count, 6);
#endif
        for (const QSize size : {QSize(1440, 980), QSize(1080, 700), QSize(600, 800), QSize(440, 500), QSize(440, 340)}) {
            window->setGeometry({{}, size});
            QTRY_COMPARE(window->size(), size);
            QVERIFY(QMetaObject::invokeMethod(window, "showAbout"));
            QTRY_VERIFY(panel->property("opened").toBool());
            QVERIFY(QQuickTest::qWaitForPolish(window));
            const auto name = QString("%1x%2").arg(size.width()).arg(size.height());
            const auto box = [&](const QString &item) {
                auto *found = visualItem(window->contentItem(), item);
                return found ? found->mapRectToScene(found->boundingRect()) : QRectF();
            };
            const QRectF bounds = page->mapRectToScene(page->boundingRect());
            QVERIFY2(QRectF({}, QSizeF(size)).contains(bounds), qPrintable(name));
            const QStringList items{"settingsClose", "aboutVersion", "aboutWord", "aboutRule", "aboutMaps",
                                    "aboutLink0", "aboutLink1", "aboutLink2"};
            for (int i = 0; i < items.size(); ++i) {
                const auto rect = box(items[i]);
                QVERIFY2(!rect.isEmpty() && bounds.contains(rect), qPrintable(name + ' ' + items[i]));
                for (int j = 0; j < i; ++j)
                    QVERIFY2(!rect.intersects(box(items[j])), qPrintable(name + ' ' + items[i] + " on " + items[j]));
            }
            // The links end at the page's foot margin.
            QCOMPARE(bounds.bottom() - box("aboutLink2").bottom(), page->property("foot").toReal());
            QCOMPARE(box("aboutRule").left() - bounds.left(), page->property("margin").toReal());
            QCOMPARE(bounds.right() - box("aboutRule").right(), page->property("margin").toReal());

            QRectF row;
            for (int i = 0; i < count; ++i) {
                auto *frame = visualItem(window->contentItem(), QString("frame%1").arg(i));
                QVERIFY(frame);
                const auto rect = frame->mapRectToScene(frame->boundingRect());
                QVERIFY2(QRectF({}, QSizeF(size)).contains(rect) && !rect.intersects(row), qPrintable(name));
                row = rect;
                auto *label = visualItem(frame, "frameName");
                QVERIFY2(label && label->property("contentWidth").toReal() <= label->width()
                             && label->property("contentHeight").toReal() <= label->height(),
                         qPrintable(QString("%1 %2: %3 in %4").arg(name, frame->property("text").toString()).arg(label->property("contentWidth").toReal()).arg(label->width())));
            }
            if (qEnvironmentVariableIsSet("SHOTVIEW_CAPTURE")) {
                QTest::qWait(600);
                QVERIFY(window->grabWindow().save("about-" + name + ".png"));
                if (size.width() == 1440) {
                    visualItem(page, "aboutLink1")->forceActiveFocus(Qt::TabFocusReason);
                    QTest::qWait(100);
                    QVERIFY(window->grabWindow().save("about-keyboard.png"));
                }
            }
            QTest::keyClick(window, Qt::Key_Escape);
            QTRY_VERIFY(!panel->property("visible").toBool());
        }
    }

    void copySaysCopied()
    {
        const auto cleanup = qScopeGuard([] { QGuiApplication::clipboard()->clear(); });
        QTemporaryDir folder;
        for (const auto *name : {"a.jpg", "b.jpg", "c.jpg"})
            QVERIFY(QFile::copy(QStringLiteral(SAMPLE_DIR "/IMG_2846.jpg"), folder.filePath(name)));
        open(folder.filePath("b.jpg"));
        QTRY_COMPARE(session->count(), 3);
        auto *note = window->findChild<QQuickItem *>("copiedNote");
        auto *film = window->findChild<QQuickItem *>("filmstrip");
        QVERIFY(note && film && !note->isVisible());
        const auto *text = window->findChild<QQuickItem *>("copiedText");
        const auto settled = [&] { return note->isVisible() && note->opacity() == 1 && note->width() > 103; };

        session->copyPhoto();
        QTRY_VERIFY(settled());
        QVERIFY(film->isVisible()); // The photos stay on both sides.
        QCOMPARE(text->property("text").toString(), QString::fromUtf8("✓  COPIED"));
        QVERIFY(text->width() < note->width());
        QVERIFY(qAbs(note->mapRectToScene(note->boundingRect()).center().x() - window->width() / 2.) <= 1);
        if (qEnvironmentVariableIsSet("SHOTVIEW_CAPTURE"))
            QVERIFY(window->grabWindow().save("copied.png"));
        QTRY_VERIFY(!note->isVisible()); // By itself.

        // The path says it too. Another photo clears it at once.
        session->copyPath();
        QTRY_VERIFY(settled());
        session->step(1);
        QVERIFY(!note->isVisible());

        // Without a filmstrip, it still shows.
        window->setProperty("strip", false);
        session->copyPhoto();
        QTRY_VERIFY(settled());
        QVERIFY(!film->isVisible());
        if (qEnvironmentVariableIsSet("SHOTVIEW_CAPTURE")) {
            QTest::qWait(600);
            QVERIFY(window->grabWindow().save("copied-no-strip.png"));
        }

        // A question takes its place, and leaves nothing behind.
        QTest::keyClick(window, Qt::Key_Backspace);
        QTRY_VERIFY(window->property("asking").toBool());
        QVERIFY(!note->isVisible());
        QTest::keyClick(window, Qt::Key_Escape);
        QTest::qWait(1600);
        QVERIFY(!note->isVisible());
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
        // Neither Space nor a click beside the question answers yes, and Escape works from anywhere.
        QTest::keyClick(window, Qt::Key_Space);
        QVERIFY(window->property("asking").toBool());
        QVERIFY(!session->playing());
        QTest::keyClick(window, Qt::Key_Tab);
        QTest::keyClick(window, Qt::Key_Tab);
        QTest::keyClick(window, Qt::Key_Escape);
        QVERIFY(!window->property("modalOpen").toBool());
        QTest::keyClick(window, Qt::Key_Backspace);
        click("keepPhoto");
        QVERIFY(!window->property("asking").toBool());
        QTest::keyClick(window, Qt::Key_Backspace);
        QTest::mouseClick(window, Qt::LeftButton, {}, {5, window->height() / 2});
        QVERIFY(!window->property("asking").toBool());
        QCOMPARE(contents(path), first);
        if (qEnvironmentVariableIntValue("SHOTVIEW_TEST_TRASH") == 1) {
            QCOMPARE(session->path(), path);
            QTest::keyClick(window, Qt::Key_Delete);
            QTRY_VERIFY(window->property("modalOpen").toBool());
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

#ifdef Q_OS_MACOS
    void undoTrash()
    {
        if (qEnvironmentVariableIntValue("SHOTVIEW_TEST_TRASH") != 1)
            QSKIP("Set SHOTVIEW_TEST_TRASH=1 to exercise the system Trash");
        QTemporaryDir folder;
        const auto id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        const auto file = [&](const char *name) { return folder.filePath(name + id + ".jpg"); };
        for (const auto *name : {"a", "b", "c"})
            QVERIFY(QFile::copy(QStringLiteral(SAMPLE_DIR "/IMG_2846.jpg"), file(name)));
        open(file("b"));
        QTRY_COMPARE(session->count(), 3);
        session->toggleFavorite();
        session->rotate(90);
        const auto before = contents(file("b"));
        QVERIFY(!session->canUndoTrash());
        auto *note = window->findChild<QQuickItem *>("trashedNote");
        const auto settled = [&] { return note->isVisible() && note->width() > 300 && note->property("clarity") == 1; };
        const auto trash = [&] {
            QTRY_VERIFY(!session->busy() && !session->imageSource().isEmpty());
            QTest::keyClick(window, Qt::Key_Delete);
            QTRY_VERIFY(window->property("asking").toBool());
            QTest::keyClick(window, Qt::Key_Return);
        };

        trash();
        QVERIFY(!QFile::exists(file("b")));
        QCOMPARE(session->path(), file("c"));
        QTRY_VERIFY(settled());
        if (qEnvironmentVariableIsSet("SHOTVIEW_CAPTURE")) {
            QTest::qWait(500);
            QVERIFY(window->grabWindow().save("trashed.png"));
        }
        click("undoTrash");
        QCOMPARE(contents(file("b")), before);
        QCOMPARE(session->path(), file("b"));
        QVERIFY(session->favorite() && !session->canUndoTrash() && !note->isVisible());
        QCOMPARE(session->rotation(), 90);
        QTRY_COMPARE(session->count(), 3);
        QCOMPARE(session->index(), 1);

        // Two photos come back in reverse order, also after the note has left.
        trash();
        trash();
        QTRY_VERIFY(settled());
        QTest::keyClick(window, Qt::Key_Escape); // Closes the note, not ShotView.
        QVERIFY(!note->isVisible() && window->isVisible());
        session->undoTrash();
        QCOMPARE(session->path(), file("c"));
        // It never replaces another file.
        QVERIFY(replaceFile(file("b"), "other"));
        session->undoTrash();
        QCOMPARE(contents(file("b")), QByteArray("other"));
        QVERIFY(!session->error().isEmpty() && session->canUndoTrash());
        QVERIFY(QFile::remove(file("b")));
        session->undoTrash();
        QCOMPARE(contents(file("b")), before);
        QVERIFY(session->error().isEmpty());

        // The only photo of a folder.
        QVERIFY(QFile::remove(file("a")) && QFile::remove(file("c")));
        open(file("b"));
        QTRY_VERIFY(!session->folderReading());
        QCOMPARE(session->count(), 1);
        trash();
        QCOMPARE(session->count(), 0);
        QCOMPARE(session->errorAction(), "Undo");
        if (qEnvironmentVariableIsSet("SHOTVIEW_CAPTURE")) {
            QTest::qWait(800);
            QVERIFY(window->grabWindow().save("trashed-last.png"));
        }
        session->resolveError();
        QCOMPARE(session->path(), file("b"));
        QCOMPARE(contents(file("b")), before);
        session->toggleFavorite();
    }
#endif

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

    void returnToEditedPhoto()
    {
        const auto path = dir.filePath("edited elsewhere.jpg");
        QVERIFY(replaceFile(path, first));
        open(path);
        const auto before = session->thumbnail();
        session->setActive(false);
        session->setActive(true);
        QVERIFY(!session->busy());
        QCOMPARE(session->thumbnail(), before);
        QVERIFY(replaceFile(path, second));
        session->setActive(true);
        QTRY_VERIFY(!session->busy());
        QVERIFY(session->thumbnail() != before);
        // A photo that is gone stays on screen.
        const auto shown = session->imageSource();
        QVERIFY(QFile::remove(path));
        session->setActive(true);
        QCOMPARE(session->imageSource(), shown);
        QVERIFY(session->error().isEmpty());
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
