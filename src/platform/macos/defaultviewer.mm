#include "platform/macos/defaultviewer.h"

#import <AppKit/AppKit.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>

#include <QDate>
#include <QFileInfo>
#include <QPointer>
#include <QSettings>

namespace {
bool isRaw(const QString &identifier)
{
    return [[UTType typeWithIdentifier:identifier.toNSString()] conformsToType:UTTypeRAWImage];
}
}

std::optional<DefaultViewer::Available> DefaultViewer::availableFormats() const
{
    NSBundle *bundle = NSBundle.mainBundle;
    NSArray *documents = [bundle objectForInfoDictionaryKey:@"CFBundleDocumentTypes"];
    NSArray *identifiers = documents.firstObject[@"LSItemContentTypes"];
    if (!identifiers.count || !bundle.bundleIdentifier)
        return std::nullopt;

    Available available;
    bool recognized = false;
    for (NSString *identifier in identifiers) {
        UTType *type = [UTType typeWithIdentifier:identifier];
        if (!type)
            continue;
        recognized = true;
        NSURL *url = [NSWorkspace.sharedWorkspace URLForApplicationToOpenContentType:type];
        const bool own = url && [[NSBundle bundleWithURL:url].bundleIdentifier isEqual:bundle.bundleIdentifier];
        Formats &formats = own ? available.own : available.others;

        QString label = QString::fromNSString(type.preferredFilenameExtension).toUpper();
        if (label == "JPG")
            label = "JPEG";
        if (label == "TIF")
            label = "TIFF";
        if (label.isEmpty() || available.own.contains(label) || available.others.contains(label))
            label = QString::fromNSString(identifier);
        formats.insert(label, QString::fromNSString(identifier));
    }
    if (!recognized)
        return std::nullopt;
    return available;
}

QStringList DefaultViewer::rawFormats() const
{
    QStringList raw;
    for (const auto *formats : {&m_formats, &m_defaults}) {
        for (const auto &[label, identifier] : formats->asKeyValueRange()) {
            if (isRaw(identifier))
                raw.append(label);
        }
    }
    raw.sort();
    return raw;
}

DefaultViewer::DefaultViewer(QObject *parent)
    : QObject(parent)
{
    QSettings settings;
    m_offered = !settings.value("visitedBefore").toBool();
    settings.setValue("visitedBefore", true);
}

bool DefaultViewer::refresh()
{
    if (busy())
        return false;
    const auto available = availableFormats();
    m_formats = available ? available->others : Formats{};
    m_defaults = available ? available->own : Formats{};
    // The default may have changed in Finder since the question appeared.
    if (m_offer == "ask" && !m_formats.contains(m_offerFormat))
        m_offer.clear();
    m_status.clear();
    if (!available)
        m_status = tr("Couldn’t check default apps. Try reopening Preferences.");
    else if (m_formats.isEmpty())
        m_status = tr("ShotView is your default viewer for all supported photo formats.");
    emit changed();
    return available.has_value();
}

void DefaultViewer::makeDefault(const QString &format)
{
    change(format, false);
}

void DefaultViewer::giveBack(const QString &format)
{
    change(format, true);
    // Someone who takes a format away does not want to be asked about it again.
    if (busy())
        QSettings().setValue("defaultOffers/" + format, "closed");
}

void DefaultViewer::change(const QString &format, bool toPreview)
{
    const QString identifier = (toPreview ? m_defaults : m_formats).value(format);
    if (busy() || identifier.isEmpty())
        return;
    // A Finder change since Preferences opened may have made this request unnecessary.
    const auto available = availableFormats();
    if (!available || (toPreview ? available->own : available->others).value(format) != identifier) {
        refresh();
        return;
    }
    // Choosing the format in Preferences answers the question about it as well.
    if (m_offer == "ask" && format == m_offerFormat) {
        QSettings().setValue("defaultOffers/" + format, "closed");
        m_offer.clear();
    }
    m_requested = format;
    m_givingBack = toPreview;
    m_status = tr("Waiting for macOS to confirm %1…").arg(format);
    emit changed();
    request(identifier, toPreview);
}

void DefaultViewer::request(const QString &identifier, bool toPreview)
{
    QPointer<DefaultViewer> viewer(this);
    const auto done = ^(NSError *) {
        dispatch_async(dispatch_get_main_queue(), ^{
            if (viewer)
                viewer->finished();
        });
    };
    NSURL *app = toPreview ? [NSWorkspace.sharedWorkspace URLForApplicationWithBundleIdentifier:@"com.apple.Preview"]
                           : NSBundle.mainBundle.bundleURL;
    if (!app) {
        done(nil);
        return;
    }
    [NSWorkspace.sharedWorkspace setDefaultApplicationAtURL:app
                                         toOpenContentType:[UTType typeWithIdentifier:identifier.toNSString()]
                                         completionHandler:done];
}

void DefaultViewer::finished()
{
    const QString format = m_requested;
    m_requested.clear();
    // Read back the actual default, including when the user declines the system dialog.
    const bool known = refresh();
    const bool own = m_defaults.contains(format);
    if (known) {
        if (own == m_givingBack)
            m_status = tr("The default for %1 hasn’t changed.").arg(format);
        else if (m_givingBack)
            m_status = tr("Preview now opens %1 photos by default.").arg(format);
        else if (!m_formats.isEmpty())
            m_status = tr("ShotView now opens %1 photos by default.").arg(format);
    }
    if (m_offer == "waiting")
        m_offer = own ? "done" : "";
    emit changed();
}

void DefaultViewer::offerFor(const QString &photo)
{
    if (m_offered || busy())
        return;
    QSettings settings;
    UTType *type = [UTType typeWithFilenameExtension:QFileInfo(photo).suffix().toNSString()];
    refresh();
    const auto format = m_formats.key(QString::fromNSString(type.identifier));
    const auto key = "defaultOffers/" + format;
    const auto last = settings.value(key).toString();
    const auto today = QDate::currentDate().toString(Qt::ISODate);
    if (format.isEmpty() || last == "closed" || last == today)
        return;
    // Recorded now, so quitting without an answer counts as ignoring it.
    settings.setValue(key, last.isEmpty() ? today : "closed");
    m_offered = true;
    m_offer = "ask";
    m_offerFormat = format;
    emit changed();
}

void DefaultViewer::acceptOffer(const QString &format)
{
    if (m_offer != "ask" || !m_formats.contains(format))
        return;
    QSettings().setValue("defaultOffers/" + format, "closed");
    m_offerFormat = format;
    m_offer = "waiting";
    emit changed();
    makeDefault(format);
    // Nothing was requested, because the default changed in the meantime.
    if (!busy())
        closeOffer();
}

void DefaultViewer::closeOffer()
{
    if (m_offer.isEmpty() || busy())
        return;
    m_offer.clear();
    emit changed();
}
