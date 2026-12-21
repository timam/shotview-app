#pragma once

#include <QString>

#if defined(Q_OS_MACOS) || defined(Q_OS_WIN)
void revealInFileManager(const QString &path);
#else
inline void revealInFileManager(const QString &) {}
#endif
