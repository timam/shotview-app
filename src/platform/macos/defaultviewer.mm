#include "platform/macos/defaultviewer.h"

#import <AppKit/AppKit.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>

#include <QDate>
#include <QFileInfo>
#include <QPointer>
#include <QSettings>

std::optional<DefaultViewer::Formats> DefaultViewer::availableFormats() const
{
    NSBundle *bundle = NSBundle.mainBundle;
    NSArray *documents = [bundle objectForInfoDictionaryKey:@"CFBundleDocumentTypes"];
    NSArray *identifiers = documents.firstObject[@"LSItemContentTypes"];
    if (!identifiers.count || !bundle.bundleIdentifier)
        return std::nullopt;

    Formats formats;
    bool recognized = false;
    for (NSString *identifier in identifiers) {
        UTType *type = [UTType typeWithIdentifier:identifier];
        if (!type)
            continue;
        recognized = true;
        NSURL *url = [NSWorkspace.sharedWorkspace URLForApplicationToOpenContentType:type];
        if (url && [[NSBundle bundleWithURL:url].bundleIdentifier isEqual:bundle.bundleIdentifier])
            continue;

        QString label = QString::fromNSString(type.preferredFilenameExtension).toUpper();
        if (label == "JPG")
            label = "JPEG";
        if (label == "TIF")
            label = "TIFF";
        if (label.isEmpty() || formats.contains(label))
            label = QString::fromNSString(identifier);
        formats.insert(label, QString::fromNSString(identifier));
    }
    if (!recognized)
        return std::nullopt;
    return formats;
}

bool DefaultViewer::confirms() const
{
    if (@available(macOS 26.4, *))
        return true;
    return false;
}

bool DefaultViewer::refresh()
{
    if (busy())
        return false;
    const auto available = availableFormats();
    m_formats = available.value_or(Formats{});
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
    const QString identifier = m_formats.value(format);
    if (busy() || identifier.isEmpty())
        return;
    // A Finder change since Preferences opened may have made this request unnecessary.
    const auto available = availableFormats();
    if (!available || available->value(format) != identifier) {
        refresh();
        return;
    }
    m_requested = format;
    m_status = tr("Waiting for macOS to confirm %1…").arg(format);
    emit changed();
    request(identifier);
}

void DefaultViewer::request(const QString &identifier)
{
    QPointer<DefaultViewer> viewer(this);
    UTType *type = [UTType typeWithIdentifier:identifier.toNSString()];
    [NSWorkspace.sharedWorkspace setDefaultApplicationAtURL:NSBundle.mainBundle.bundleURL
                                         toOpenContentType:type
                                         completionHandler:^(NSError *) {
        dispatch_async(dispatch_get_main_queue(), ^{
            if (viewer)
                viewer->finished();
        });
    }];
}

void DefaultViewer::finished()
{
    const QString format = m_requested;
    m_requested.clear();
    // Read back the actual default, including when the user declines the system dialog.
    const bool known = refresh();
    const bool declined = m_formats.contains(format);
    if (!m_formats.isEmpty()) {
        m_status = declined ? tr("The default for %1 hasn’t changed.").arg(format)
                            : tr("ShotView now opens %1 photos by default.").arg(format);
    }
    if (m_offer == "waiting")
        m_offer = known && !declined ? "done" : "";
    emit changed();
}

void DefaultViewer::offerFor(const QString &photo)
{
    if (m_offered || busy())
        return;
    QSettings settings;
    if (!settings.value("visitedBefore").toBool()) {
        settings.setValue("visitedBefore", true);
        m_offered = true;
        return;
    }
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

void DefaultViewer::answerOffer(bool accepted)
{
    if (m_offer != "ask")
        return;
    QSettings().setValue("defaultOffers/" + m_offerFormat, "closed");
    m_offer = accepted ? "waiting" : "";
    emit changed();
    if (!accepted)
        return;
    makeDefault(m_offerFormat);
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
