#pragma once

#include <QString>

#ifdef Q_OS_MACOS
// True in the App Store build, where opening one photo does not reveal the others beside it.
bool sandboxed();
// Restores or records the user's permission for a folder. Returns whether it can be listed.
// A saved permission also covers the folders inside it.
bool claimFolderAccess(const QString &folder);
#else
inline bool sandboxed() { return false; }
inline bool claimFolderAccess(const QString &) { return true; }
#endif
