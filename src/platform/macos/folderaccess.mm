#include "platform/folderaccess.h"

#import <AppKit/AppKit.h>

#include <QByteArray>
#include <QCoreApplication>
#include <QFile>
#include <QGuiApplication>
#include <QMutex>
#include <QSettings>
#include <QStringList>
#include <QVariantMap>
#include <QWindow>

#include <algorithm>
#include <dirent.h>
#include <pwd.h>
#include <unistd.h>

namespace {
const auto settingsKey = QStringLiteral("folderAccess");

bool contains(const QString &parent, const QString &folder)
{
    return folder == parent || folder.startsWith(parent.endsWith('/') ? parent : parent + '/');
}

bool covered(const QStringList &parents, const QString &folder)
{
    return std::ranges::any_of(parents, [&](const QString &parent) { return contains(parent, folder); });
}

// In the sandbox, the usual home folder calls return the app's own container.
QString userHome()
{
    const auto *user = getpwuid(getuid());
    return user ? QFile::decodeName(user->pw_dir) : QString();
}

// access() reports folders as readable even when the sandbox blocks them, so open the folder.
bool listable(const QString &folder)
{
    DIR *directory = opendir(QFile::encodeName(folder).constData());
    return directory && closedir(directory) == 0;
}

void saveGrant(QSettings &settings, QVariantMap grants, const QString &folder)
{
    NSData *bookmark = [[NSURL fileURLWithPath:folder.toNSString() isDirectory:YES]
        bookmarkDataWithOptions:NSURLBookmarkCreationWithSecurityScope
 includingResourceValuesForKeys:nil
                  relativeToURL:nil
                          error:nil];
    if (bookmark) {
        grants.insert(folder, QByteArray::fromNSData(bookmark));
        settings.setValue(settingsKey, grants);
    }
}
}

bool sandboxed()
{
    return qEnvironmentVariableIsSet("APP_SANDBOX_CONTAINER_ID");
}

bool claimFolderAccess(const QString &folder, bool chosen)
{
    if (folder.isEmpty())
        return true;
    if (!sandboxed()) {
        // macOS asks about the folder here, where the caller can time it. A chosen folder may be on the GUI thread.
        if (!chosen)
            listable(folder);
        return true;
    }
    static QMutex mutex;
    // Access stays open until exit because decoders use these paths on worker threads.
    static QStringList opened;
    @autoreleasepool {
        QMutexLocker lock(&mutex);
        QSettings settings;
        const auto grants = settings.value(settingsKey).toMap();
        for (auto grant = grants.begin(); grant != grants.end() && !covered(opened, folder); ++grant) {
            if (!contains(grant.key(), folder))
                continue;
            BOOL stale = NO;
            NSURL *url = [NSURL URLByResolvingBookmarkData:grant.value().toByteArray().toNSData()
                                                   options:NSURLBookmarkResolutionWithSecurityScope
                                             relativeToURL:nil
                                       bookmarkDataIsStale:&stale
                                                     error:nil];
            // Keep a permission that fails: its drive may only be disconnected.
            if (![url startAccessingSecurityScopedResource])
                continue;
            if (stale)
                saveGrant(settings, grants, grant.key());
            opened.append(grant.key());
        }
        // A folder chosen again may be a reformatted card, which needs a new permission.
        if (chosen && (!covered(opened, folder) || opened.contains(folder)) && listable(folder)) {
            saveGrant(settings, settings.value(settingsKey).toMap(), folder);
            if (!opened.contains(folder))
                opened.append(folder);
        }
        // Trying any other folder makes macOS ask a question that grants nothing.
        const auto home = userHome();
        if (!covered(opened, folder) && !covered({home + "/Pictures", home + "/Downloads"}, folder))
            return false;
    }
    // Outside the lock, because macOS may be waiting for the user's answer.
    return listable(folder);
}

void chooseFolderAccess(QWindow *window, const QString &folder, std::function<void(QUrl)> done)
{
    // Only a Cocoa window can hold the macOS panel.
    if (!window || QGuiApplication::platformName() != QLatin1String("cocoa"))
        return done({});
    const auto text = [](const char *source) { return QCoreApplication::translate("FolderAccess", source); };
    auto start = userHome();
    auto message = text("Allow your home folder once. ShotView won’t ask again for any folder inside it.");
    // macOS guards these separately, so allowing the home folder doesn't cover them for good.
    for (const auto *name : {"Desktop", "Documents", "Downloads"}) {
        const QString guarded = start + '/' + name;
        if (!start.isEmpty() && contains(guarded, folder)) {
            start = guarded;
            message = text("Allow your %1 folder once. ShotView won’t ask again for any folder inside it.").arg(name);
            break;
        }
    }
    if (start.isEmpty() || !contains(start, folder)) {
        const bool drive = folder.startsWith("/Volumes/");
        start = drive ? folder.section('/', 0, 2) : folder;
        message = drive ? text("Allow this drive once. ShotView won’t ask again for any folder on it.")
                        : text("Allow this folder once. ShotView won’t ask again for any folder inside it.");
    }
    NSOpenPanel *panel = [NSOpenPanel openPanel];
    panel.canChooseDirectories = YES;
    panel.canChooseFiles = NO;
    panel.directoryURL = [NSURL fileURLWithPath:start.toNSString() isDirectory:YES];
    panel.prompt = text("Allow").toNSString();
    panel.message = message.toNSString();
    auto *view = reinterpret_cast<NSView *>(window->winId());
    [panel beginSheetModalForWindow:view.window completionHandler:^(NSModalResponse response) {
        done(response == NSModalResponseOK ? QUrl::fromNSURL(panel.URL) : QUrl());
    }];
}
