#pragma once

#include <QString>
#include <QUrl>

#include <functional>

class QWindow;

#ifdef Q_OS_MACOS
// True in the App Store build, where opening one photo does not reveal the others beside it.
bool sandboxed();
// Restores the user's permission for a folder, or records it when they just chose that folder.
// Returns whether it can be listed. A saved permission also covers the folders inside it.
// Outside the sandbox it is always true, and reading the folder reports a refusal.
// Unless the folder was chosen, macOS may ask the user about it, which blocks the calling thread until they answer.
bool claimFolderAccess(const QString &folder, bool chosen = false);
// Opens the macOS window that gives access to Desktop, Documents or Downloads if the folder is there,
// otherwise to the home folder or the folder’s drive.
// Passes the folder the user allowed, or an empty URL when they cancel.
void chooseFolderAccess(QWindow *window, const QString &folder, std::function<void(QUrl)> done);
#else
inline bool sandboxed() { return false; }
inline bool claimFolderAccess(const QString &, bool = false) { return true; }
#endif
