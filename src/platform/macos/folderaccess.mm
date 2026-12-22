#include "platform/folderaccess.h"

#import <Foundation/Foundation.h>

#include <QByteArray>
#include <QFile>
#include <QSettings>
#include <QStringList>
#include <QVariantMap>

#include <dirent.h>

namespace {
const auto settingsKey = QStringLiteral("folderAccess");

QString grantedParent(const QStringList &parents, const QString &folder)
{
    for (const auto &parent : parents) {
        if (folder == parent || folder.startsWith(parent.endsWith('/') ? parent : parent + '/'))
            return parent;
    }
    return {};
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
    if (!sandboxed() || folder.isEmpty())
        return true;
    // Access stays open until exit because decoders use these paths on worker threads.
    static QStringList opened;
    if (!grantedParent(opened, folder).isEmpty())
        return listable(folder);
    @autoreleasepool {
        QSettings settings;
        auto grants = settings.value(settingsKey).toMap();
        if (const auto parent = grantedParent(grants.keys(), folder); !parent.isEmpty()) {
            BOOL stale = NO;
            NSURL *url = [NSURL URLByResolvingBookmarkData:grants.value(parent).toByteArray().toNSData()
                                                   options:NSURLBookmarkResolutionWithSecurityScope
                                             relativeToURL:nil
                                       bookmarkDataIsStale:&stale
                                                     error:nil];
            if ([url startAccessingSecurityScopedResource] && listable(folder)) {
                if (stale)
                    saveGrant(settings, grants, parent);
                opened.append(parent);
                return true;
            }
            grants.remove(parent);
            settings.setValue(settingsKey, grants);
        }
        // Trying a folder the user has not chosen makes macOS ask a question that grants nothing.
        if (!chosen || !listable(folder))
            return false;
        saveGrant(settings, grants, folder);
        opened.append(folder);
        return true;
    }
}
