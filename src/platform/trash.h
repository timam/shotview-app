#pragma once

#include <QString>

// Called only after confirmation. Never falls back to permanent removal.
// On macOS, inTrash receives the file's new place.
bool moveToTrash(const QString &path, QString *error, QString *inTrash = nullptr);
// Never replaces a file that has taken its old place.
bool restoreFromTrash(const QString &inTrash, const QString &path);
