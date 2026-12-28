#include "platform/macos/openin.h"

#include "imaging/imaging.h"

#import <AppKit/AppKit.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>

#include <QFileInfo>
#include <QGuiApplication>
#include <QPainter>
#include <QPainterPath>
#include <QPointer>
#include <QSettings>
#include <QWindow>

#include <algorithm>
#include <functional>
#include <utility>
#include <vector>

namespace {
constexpr auto addedKey = "openIn/added";

QString settingsKey(bool raw)
{
    return raw ? "openIn/usualRaw" : "openIn/usual";
}

NSURL *applicationUrl(const QString &id)
{
    return [NSWorkspace.sharedWorkspace URLForApplicationWithBundleIdentifier:id.toNSString()];
}

bool has(const QList<OpenIn::App> &apps, const QString &id)
{
    return std::ranges::find(apps, id, &OpenIn::App::id) != apps.end();
}
}

OpenIn::OpenIn(QObject *parent) : QObject(parent)
{
    connect(qGuiApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
        if (state == Qt::ApplicationActive)
            refresh();
    });
}

void OpenIn::setPhoto(const QString &photo)
{
    if (photo == m_photo)
        return;
    m_photo = photo;
    emit changed();
}

void OpenIn::refresh()
{
    const auto before = std::exchange(m_apps, {});
    const auto suffix = QFileInfo(m_photo).suffix().toLower();
    if (!m_photo.isEmpty() && before.value(suffix) != list())
        emit changed();
}

QList<OpenIn::App> OpenIn::list() const
{
    if (m_photo.isEmpty())
        return {};
    const auto suffix = QFileInfo(m_photo).suffix().toLower();
    auto known = m_apps.find(suffix);
    if (known == m_apps.end())
        known = m_apps.insert(suffix, installed(m_photo, QSettings().value(addedKey).toStringList()));
    return *known;
}

QString OpenIn::usualId() const
{
    const auto known = list();
    const bool raw = Imaging::isRaw(m_photo);
    for (const bool kind : {raw, !raw}) {
        const auto id = QSettings().value(settingsKey(kind)).toString();
        if (!id.isEmpty() && has(known, id))
            return id;
    }
    return {};
}

QVariantList OpenIn::apps() const
{
    auto sorted = list();
    const QSettings settings;
    const QStringList picked = settings.value(addedKey).toStringList()
        << settings.value(settingsKey(false)).toString() << settings.value(settingsKey(true)).toString();
    for (auto &app : sorted)
        app.likely = app.likely || picked.contains(app.id);
    std::ranges::sort(sorted, [](const App &a, const App &b) {
        return a.likely != b.likely ? a.likely : a.name.localeAwareCompare(b.name) < 0;
    });
    QVariantList apps;
    for (const auto &app : sorted)
        apps.append(QVariantMap{{"id", app.id}, {"name", app.name}, {"likely", app.likely}});
    return apps;
}

QVariantMap OpenIn::usual() const
{
    const auto id = usualId();
    for (const auto &app : list()) {
        if (app.id == id)
            return {{"id", app.id}, {"name", app.name}};
    }
    return {};
}

void OpenIn::makeUsual(const QString &id)
{
    QSettings().setValue(settingsKey(Imaging::isRaw(m_photo)), id);
    emit changed();
}

void OpenIn::open(const QString &id)
{
    if (!m_photo.isEmpty())
        launch(m_photo, id);
}

QList<OpenIn::App> OpenIn::installed(const QString &photo, const QStringList &added) const
{
    QList<App> apps;
    @autoreleasepool {
        UTType *type = [UTType typeWithFilenameExtension:QFileInfo(photo).suffix().toNSString()];
        NSMutableArray<NSURL *> *urls = [NSMutableArray array];
        if (type)
            [urls addObjectsFromArray:[NSWorkspace.sharedWorkspace URLsForApplicationsToOpenContentType:type]];
        for (const auto &id : added) {
            if (NSURL *url = applicationUrl(id))
                [urls addObject:url];
        }
        for (NSURL *url in urls) {
            NSBundle *bundle = [NSBundle bundleWithURL:url];
            const auto id = QString::fromNSString(bundle.bundleIdentifier);
            // macOS lists every copy of an app, and ShotView itself.
            if (id.isEmpty() || [bundle.bundleIdentifier isEqual:NSBundle.mainBundle.bundleIdentifier]
                || has(apps, id))
                continue;
            auto name = QString::fromNSString([NSFileManager.defaultManager displayNameAtPath:url.path]);
            if (name.endsWith(".app"))
                name.chop(4);
            NSString *category = [bundle objectForInfoDictionaryKey:@"LSApplicationCategoryType"];
            const bool photos = [category isEqual:@"public.app-category.photography"]
                || [category isEqual:@"public.app-category.graphics-design"] || id == "com.apple.Preview";
            apps.append({id, name, photos});
        }
    }
    return apps;
}

void OpenIn::launch(const QString &photo, const QString &id)
{
    NSURL *app = applicationUrl(id);
    if (!app)
        return launched(id, false);
    const auto name = QFileInfo(QString::fromNSString(app.path)).completeBaseName();
    QPointer<OpenIn> self(this);
    [NSWorkspace.sharedWorkspace openURLs:@[[NSURL fileURLWithPath:photo.toNSString()]]
                     withApplicationAtURL:app
                            configuration:[NSWorkspaceOpenConfiguration configuration]
                        completionHandler:^(NSRunningApplication *, NSError *error) {
        const bool opened = !error;
        dispatch_async(dispatch_get_main_queue(), ^{
            if (self)
                self->launched(name, opened);
        });
    }];
}

void OpenIn::launched(const QString &name, bool opened)
{
    if (!opened)
        emit failed(name);
    else if (QGuiApplication::platformName() == QLatin1String("cocoa"))
        [NSApp hide:nil]; // Otherwise the dimmed photo stays behind the other app's window.
}

void OpenIn::chooseOther(QWindow *window)
{
    // Only a Cocoa window can hold the macOS panel.
    if (!window || QGuiApplication::platformName() != QLatin1String("cocoa"))
        return;
    NSOpenPanel *panel = [NSOpenPanel openPanel];
    panel.allowedContentTypes = @[UTTypeApplicationBundle];
    panel.directoryURL = [NSURL fileURLWithPath:@"/Applications" isDirectory:YES];
    QPointer<OpenIn> self(this);
    [panel beginSheetModalForWindow:reinterpret_cast<NSView *>(window->winId()).window
                  completionHandler:^(NSModalResponse response) {
        if (!self || response != NSModalResponseOK)
            return;
        const auto id = QString::fromNSString([NSBundle bundleWithURL:panel.URL].bundleIdentifier);
        if (id.isEmpty()) {
            emit self->failed(QFileInfo(QString::fromNSString(panel.URL.path)).completeBaseName());
            return;
        }
        if (!has(self->list(), id)) {
            QSettings settings;
            settings.setValue(addedKey, settings.value(addedKey).toStringList() << id);
            self->m_apps.clear();
            emit self->changed();
        }
        emit self->chosen(id);
    }];
}

QImage whiteIcon(const QImage &icon, int size)
{
    QImage result(size, size, QImage::Format_ARGB32_Premultiplied);
    result.fill(Qt::transparent);
    auto picture = icon.convertToFormat(QImage::Format_ARGB32);
    QRect bounds;
    int solid = 0;
    for (int y = 0; y < picture.height(); ++y) {
        const auto *line = reinterpret_cast<const QRgb *>(picture.constScanLine(y));
        for (int x = 0; x < picture.width(); ++x) {
            if (qAlpha(line[x]) > 200) {
                bounds |= QRect(x, y, 1, 1);
                ++solid;
            }
        }
    }
    if (bounds.isEmpty())
        return result;
    picture = picture.copy(bounds);
    const int width = picture.width();
    const int height = picture.height();
    // The value below which this share of them lies.
    const auto level = [](std::vector<int> values, double share) {
        const auto place = values.begin() + std::ptrdiff_t(share * (values.size() - 1));
        std::ranges::nth_element(values, place);
        return *place;
    };

    std::function<double(QRgb)> white;
    QPainterPath inside;
    if (solid > .9 * width * height) {
        // Most icons are a symbol on a filled tile. The tile's color is the one near its edges.
        std::vector<int> edge;
        for (int i = 0; i <= 32; ++i) {
            const double along = .25 + i / 64.;
            const int x = int(along * (width - 1));
            const int y = int(along * (height - 1));
            for (const auto pixel : {picture.pixel(x, height / 12), picture.pixel(x, height - 1 - height / 12),
                                     picture.pixel(width / 12, y), picture.pixel(width - 1 - width / 12, y)})
                edge.push_back(qGray(pixel));
        }
        const int tile = level(edge, .5);
        const int direction = tile < 153 ? 1 : -1;
        // Leaves out the shine along the tile's edge.
        inside.addRoundedRect(QRectF(0, 0, width, height).adjusted(.07 * width, .07 * height, -.07 * width, -.07 * height),
                              .17 * width, .17 * height);
        std::vector<int> marks;
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                const int mark = direction * (qGray(picture.pixel(x, y)) - tile);
                if (mark > 20 && inside.contains(QPointF(x, y)))
                    marks.push_back(mark);
            }
        }
        const double strong = marks.size() > .01 * width * height ? level(marks, .7) : 128;
        // Steep, so that shades of gray mostly become white or clear.
        white = [=](QRgb pixel) { return (direction * (qGray(pixel) - tile) / strong - .2) / .45; };
    } else {
        std::vector<int> grays;
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                if (qAlpha(picture.pixel(x, y)) > 200)
                    grays.push_back(qGray(picture.pixel(x, y)));
            }
        }
        inside.addRect(0, 0, width, height);
        const int dark = level(grays, .05);
        const double range = std::max(25, level(grays, .95) - dark);
        white = [=](QRgb pixel) { return .3 + .7 * std::clamp((qGray(pixel) - dark) / range, 0., 1.); };
    }

    QRect symbol;
    for (int y = 0; y < height; ++y) {
        auto *line = reinterpret_cast<QRgb *>(picture.scanLine(y));
        for (int x = 0; x < width; ++x) {
            const double value = inside.contains(QPointF(x, y)) ? std::clamp(white(line[x]), 0., 1.) : 0;
            line[x] = qRgba(255, 255, 255, int(qAlpha(line[x]) * value));
            if (qAlpha(line[x]) > 75)
                symbol |= QRect(x, y, 1, 1);
        }
    }
    if (symbol.isEmpty())
        return result;
    const auto fitted = picture.copy(symbol).convertToFormat(QImage::Format_ARGB32_Premultiplied)
                            .scaled(size, size, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    QPainter(&result).drawImage((size - fitted.width()) / 2, (size - fitted.height()) / 2, fitted);
    return result;
}

QImage AppIconProvider::requestImage(const QString &id, QSize *size, const QSize &requestedSize)
{
    constexpr int side = 256;
    constexpr QLatin1StringView colorPrefix("color/");
    const bool color = id.startsWith(colorPrefix);
    QImage icon(side, side, QImage::Format_ARGB32_Premultiplied);
    icon.fill(Qt::transparent);
    @autoreleasepool {
        if (NSURL *app = applicationUrl(color ? id.sliced(colorPrefix.size()) : id)) {
            const auto space = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
            const auto context = CGBitmapContextCreate(icon.bits(), side, side, 8, icon.bytesPerLine(), space,
                kCGImageAlphaPremultipliedFirst | kCGBitmapByteOrder32Host);
            CGColorSpaceRelease(space);
            if (context) {
                [NSGraphicsContext saveGraphicsState];
                NSGraphicsContext.currentContext = [NSGraphicsContext graphicsContextWithCGContext:context flipped:NO];
                // The real path, because an icon taken through a link has an arrow on it.
                [[NSWorkspace.sharedWorkspace iconForFile:app.URLByResolvingSymlinksInPath.path]
                    drawInRect:NSMakeRect(0, 0, side, side)];
                [NSGraphicsContext restoreGraphicsState];
                CGContextRelease(context);
            }
        }
    }
    const int width = requestedSize.width() > 0 ? requestedSize.width() : 40;
    const auto result = color ? icon.scaled(width, width, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                              : whiteIcon(icon, width);
    if (size)
        *size = result.size();
    return result;
}
