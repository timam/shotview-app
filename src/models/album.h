#pragma once

#include <QDateTime>
#include <QList>
#include <QSet>
#include <QString>
#include <QSqlDatabase>

struct Photo {
    QString path;
    QString version;
    QDateTime modified;
    qint64 bytes;
    QString alternate;
    // The thumbnail's key where that is the other file's: both show the same picture. Empty for its own.
    QString picture;

    explicit Photo(const QString &file);
    QString key() const;
    // The format next to the RAW, JPEG or HEIC. Empty without a pair.
    QString pair() const;
    bool unchanged() const;
    // The other file of the pair, in front of this one.
    Photo turned() const;
};

QList<Photo> scanFolder(const QString &folder, int sortMode, bool groupRaw,
                        bool favoritesOnly, const QSet<QString> &favorites);

class FavoritesStore
{
public:
    FavoritesStore();
    ~FavoritesStore();
    Q_DISABLE_COPY_MOVE(FavoritesStore)
    bool setFavorite(const QString &path, bool enabled);
    QSet<QString> paths;
    bool available = false;

private:
    QSqlDatabase db;
};
