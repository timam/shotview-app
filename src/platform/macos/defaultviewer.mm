#include "platform/macos/defaultviewer.h"

#import <AppKit/AppKit.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>

#include <QPointer>
#include <QSettings>

#include <algorithm>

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

void DefaultViewer::refresh()
{
    if (busy())
        return;
    const auto available = availableFormats();
    m_formats = available.value_or(Formats{});
    m_status.clear();
    if (!available)
        m_status = tr("Couldn’t check default apps. Try reopening Preferences.");
    else if (m_formats.isEmpty())
        m_status = tr("ShotView is your default viewer for all supported photo formats.");
    emit changed();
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
    refresh();
    const bool declined = m_formats.contains(format);
    if (declined)
        m_queue.clear();
    if (!m_formats.isEmpty()) {
        m_status = declined ? tr("The default for %1 hasn’t changed.").arg(format)
                            : tr("ShotView now opens %1 photos by default.").arg(format);
        emit changed();
    }
    requestNext();
}

void DefaultViewer::offer()
{
    if (m_offerChecked)
        return;
    m_offerChecked = true;
    QSettings settings;
    if (settings.value("defaultViewerOffered").toBool())
        return;
    refresh();
    const QStringList common{"JPEG", "PNG", "HEIC"};
    if (!std::ranges::all_of(common, [this](const QString &format) { return m_formats.contains(format); }))
        return;
    settings.setValue("defaultViewerOffered", true);
    m_queue = common;
    m_offering = true;
    emit changed();
}

void DefaultViewer::answerOffer(bool accepted)
{
    if (!m_offering)
        return;
    m_offering = false;
    if (!accepted)
        m_queue.clear();
    emit changed();
    requestNext();
}

void DefaultViewer::requestNext()
{
    // macOS confirms one format at a time. makeDefault() skips any that changed meanwhile.
    while (!busy() && !m_queue.isEmpty())
        makeDefault(m_queue.takeFirst());
}
