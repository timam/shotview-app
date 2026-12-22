#pragma once

#include <QString>

#ifdef Q_OS_MACOS
// True in the App Store build, where opening one photo does not reveal the others beside it.
bool sandboxed();
// Restores the user's permission for a folder, or records it when they just chose that folder.
// Returns whether it can be listed. A saved permission also covers the folders inside it.
bool claimFolderAccess(const QString &folder, bool chosen = false);
#else
inline bool sandboxed() { return false; }
inline bool claimFolderAccess(const QString &, bool = false) { return true; }
#endif
