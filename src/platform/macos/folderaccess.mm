#include "platform/folderaccess.h"

#import <Foundation/Foundation.h>

#include <QByteArray>
#include <QFileInfo>
#include <QSettings>
#include <QVariantMap>

namespace {
const auto settingsKey = QStringLiteral("folderAccess");

QString grantedParent(const QVariantMap &grants, const QString &folder)
{
    for (auto it = grants.begin(); it != grants.end(); ++it) {
        if (folder == it.key() || folder.startsWith(it.key().endsWith('/') ? it.key() : it.key() + '/'))
            return it.key();
    }
    return {};
}
}

bool sandboxed()
{
    return qEnvironmentVariableIsSet("APP_SANDBOX_CONTAINER_ID");
}

bool claimFolderAccess(const QString &folder)
{
    if (!sandboxed() || folder.isEmpty())
        return true;
    @autoreleasepool {
        QSettings settings;
        auto grants = settings.value(settingsKey).toMap();
        auto parent = grantedParent(grants, folder);
        if (!parent.isEmpty() && !QFileInfo(folder).isReadable()) {
            BOOL stale = NO;
            NSURL *url = [NSURL URLByResolvingBookmarkData:grants.value(parent).toByteArray().toNSData()
                                                   options:NSURLBookmarkResolutionWithSecurityScope
                                             relativeToURL:nil
                                       bookmarkDataIsStale:&stale
                                                     error:nil];
            // Access stays open until exit because decoders use these paths on worker threads.
            const bool opened = [url startAccessingSecurityScopedResource];
            if (!opened || stale || !QFileInfo(folder).isReadable()) {
                grants.remove(parent);
                settings.setValue(settingsKey, grants);
                parent.clear();
            }
        }
        if (!QFileInfo(folder).isReadable())
            return false;
        if (parent.isEmpty()) {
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
        return true;
    }
}
