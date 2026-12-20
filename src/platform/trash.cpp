#include "trash.h"

#include <QFile>
#include <QFileInfo>

#ifdef Q_OS_WIN
bool recycleFile(const QString &path);
#endif

bool moveToTrash(const QString &path, QString *error)
{
    const QFileInfo file(path);
    if (!file.exists()) {
        *error = QStringLiteral("Photo not found");
        return false;
    }
#ifdef Q_OS_WIN
    *error = QStringLiteral("Couldn’t move to Recycle Bin");
#else
    *error = QStringLiteral("Couldn’t move to Trash");
#endif
    if (!file.isAbsolute() || !file.isFile() || file.isSymLink() || path.contains(QChar::Null))
        return false;
#ifdef Q_OS_WIN
    const bool moved = recycleFile(path);
#else
    const bool moved = QFile::moveToTrash(path);
#endif
    if (moved)
        error->clear();
    return moved;
}
