#pragma once

#include <QByteArray>
#include <QString>

// File identity and change time. An empty result cannot authorize a write.
QString fileVersion(const QString &path);
// Hash of the contents, or empty if they cannot be read. Reads the whole file.
QByteArray fileDigest(const QString &path);
