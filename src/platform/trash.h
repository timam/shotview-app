#pragma once

#include <QString>

// Called only after confirmation. Never falls back to permanent removal.
bool moveToTrash(const QString &path, QString *error);
