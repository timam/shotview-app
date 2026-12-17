#include "trash.h"

#include <QFile>
#include <QFileInfo>

#ifdef Q_OS_WIN
bool recycleFile(const QString &path);
#endif

bool moveToTrash(const QString &path, QString *error)
{
    const QFileInfo file(path);
    if (!file.isAbsolute() || !file.isFile() || file.isSymLink() || path.contains(QChar::Null)) {
        *error = QStringLiteral("Choose an existing photo file to move to Trash.");
        return false;
    }
#ifdef Q_OS_WIN
    if (recycleFile(path))
        return true;
    *error = QStringLiteral("Cannot recycle this photo. Check the drive and Recycle Bin settings.");
#else
    if (QFile::moveToTrash(path))
        return true;
    *error = QStringLiteral("Cannot move this photo to Trash. Check the folder permissions.");
#endif
    return false;
}
