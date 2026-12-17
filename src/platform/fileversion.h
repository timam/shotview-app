#pragma once

#include <QString>

// File identity and change time. An empty result cannot authorize a write.
QString fileVersion(const QString &path);
