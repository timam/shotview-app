#include "album.h"
#include "platform/fileversion.h"
#include "imaging/imaging.h"
#include <QCollator>
#include <QDir>
#include <QFileInfo>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QUuid>

Photo::Photo(const QString &file) : path(file), version(fileVersion(file))
{
    const QFileInfo info(path);
    modified = info.lastModified();
    bytes = info.size();
}

QString Photo::key() const
{
    return version + ':' + QString::number(modified.toMSecsSinceEpoch())
        + '/' + QString::number(bytes) + '/' + path;
}

bool Photo::unchanged() const
{
    return !version.isEmpty() && modified.isValid() && Photo(path).key() == key();
}

QList<Photo> scanFolder(const QString &folder, int sortMode, bool groupRaw,
                        bool favoritesOnly, const QSet<QString> &favorites)
{
    const auto formats = Imaging::extensions();
    QList<Photo> photos;
    QHash<QString,int> raw, jpeg;
    for (const auto &info : QDir(folder).entryInfoList(QDir::Files, QDir::NoSort)) {
        const QString ext = info.suffix().toLower();
        const auto path = info.absoluteFilePath();
        if (!formats.contains(ext) || (favoritesOnly && !favorites.contains(path)))
            continue;
        const bool isJpeg = ext == "jpeg" || ext == "jpg" || ext == "jpe" || ext == "jfif";
        if (groupRaw && (isJpeg || Imaging::isRaw(path))) {
            const auto name = info.completeBaseName().toCaseFolded();
            auto &opposite = isJpeg ? raw : jpeg;
            if (auto it = opposite.find(name); it != opposite.end()) {
                auto &entry = photos[*it];
                if (isJpeg) {
                    const auto other = entry.path;
                    entry = Photo(path);
                    entry.alternate = other;
                } else {
                    entry.alternate = path;
                }
                opposite.erase(it);
                continue;
            }
            (isJpeg ? jpeg : raw).insert(name, photos.size());
        }
        photos.emplaceBack(path);
    }
    // macOS's collation service crashes when two threads use it for the first time at once.
    static const int firstUse = QCollator(QLocale::English).compare(u"a", u"b");
    Q_UNUSED(firstUse)
    QCollator order(QLocale::English);
    order.setNumericMode(true);
    order.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(photos.begin(), photos.end(), [&](const Photo &a, const Photo &b) {
        if (sortMode && a.modified != b.modified)
            return sortMode == 1 ? a.modified > b.modified : a.modified < b.modified;
        const auto result = order.compare(a.path, b.path);
        return result ? result < 0 : a.path < b.path;
    });
    return photos;
}

FavoritesStore::FavoritesStore()
{
    QDir dir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation));
    if (!dir.mkpath("."))
        return;
    db = QSqlDatabase::addDatabase("QSQLITE", QUuid::createUuid().toString());
    db.setDatabaseName(dir.filePath("favorites.sqlite"));
    if (!db.open())
        return;
    QSqlQuery query(db);
    if (!query.exec("CREATE TABLE IF NOT EXISTS favorites(path TEXT PRIMARY KEY)")
        || !query.exec("SELECT path FROM favorites"))
        return;
    while (query.next())
        paths.insert(query.value(0).toString());
    available = true;
}

FavoritesStore::~FavoritesStore()
{
    const auto name = db.connectionName();
    db = {};
    if (!name.isEmpty())
        QSqlDatabase::removeDatabase(name);
}

bool FavoritesStore::setFavorite(const QString &path, bool enabled)
{
    if (!available)
        return false;
    QSqlQuery query(db);
    query.prepare(enabled ? "INSERT OR IGNORE INTO favorites VALUES (?)"
                          : "DELETE FROM favorites WHERE path=?");
    query.addBindValue(path);
    if (!query.exec())
        return false;
    if (enabled)
        paths.insert(path);
    else
        paths.remove(path);
    return true;
}
