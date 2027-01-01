#pragma once

#include "imaging/imaging.h"
#include "models/album.h"
#include "models/photoprovider.h"

#include <QAbstractListModel>
#include <QRectF>
#include <QWindow>
#include <QCache>
#include <QFileInfo>
#include <QSet>
#include <QSettings>
#include <QThreadPool>
#include <QTimer>
#include <QUrl>
#include <functional>

struct DecodedPhoto {
    QImage image;
    QSize original;
    QByteArray digest;
    bool preview = false;
    bool changed = false;
};

// Nearest rows first. Direction is zero on open, then +1 or -1 while browsing.
QList<int> preloadRows(int index, int count, int direction, qsizetype cacheKiB);

class ViewerSession : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(QObject *photos READ photos CONSTANT)
    Q_PROPERTY(QString path READ path NOTIFY pathChanged)
    Q_PROPERTY(QString folderName READ folderName NOTIFY stateChanged)
    Q_PROPERTY(QStringList recentFolders READ recentFolders NOTIFY recentFoldersChanged)
    Q_PROPERTY(QString fileName READ fileName NOTIFY pathChanged)
    Q_PROPERTY(QString thumbnail READ thumbnail NOTIFY pathChanged)
    Q_PROPERTY(QString imageSource READ imageSource NOTIFY frameChanged)
    Q_PROPERTY(QString details READ details NOTIFY detailsChanged)
    Q_PROPERTY(QPointF place READ place NOTIFY detailsChanged)
    // The province and country of the place, or the sea's name.
    Q_PROPERTY(QString region READ region NOTIFY detailsChanged)
    // maker, name, and the bounds and three lines of its drawing; no lines without one.
    Q_PROPERTY(QVariantMap camera READ camera NOTIFY detailsChanged)
    Q_PROPERTY(QString error READ error NOTIFY stateChanged)
    Q_PROPERTY(QString errorAction READ errorAction NOTIFY stateChanged)
    Q_PROPERTY(QSize imageSize READ imageSize NOTIFY stateChanged)
    Q_PROPERTY(int index READ index NOTIFY stateChanged)
    Q_PROPERTY(int count READ count NOTIFY stateChanged)
    Q_PROPERTY(int rotation READ rotation NOTIFY stateChanged)
    Q_PROPERTY(bool favorite READ favorite NOTIFY stateChanged)
    Q_PROPERTY(bool favoritesOnly READ favoritesOnly NOTIFY stateChanged)
    Q_PROPERTY(QString pair READ pair NOTIFY stateChanged)
    // Whether the RAW of a pair is in front: on screen, and in the pairs browsing comes to.
    Q_PROPERTY(bool rawFront READ rawFront NOTIFY stateChanged)
    Q_PROPERTY(bool rawFirst READ rawFirst NOTIFY preferencesChanged)
    Q_PROPERTY(bool playing READ playing NOTIFY stateChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY stateChanged)
    Q_PROPERTY(bool canSave READ canSave NOTIFY stateChanged)
    Q_PROPERTY(bool reducedMotion READ reducedMotion CONSTANT)
    Q_PROPERTY(int interval READ interval WRITE setInterval NOTIFY preferencesChanged)
    Q_PROPERTY(int sortMode READ sortMode WRITE setSortMode NOTIFY preferencesChanged)
    Q_PROPERTY(bool groupRaw READ groupRaw WRITE setGroupRaw NOTIFY preferencesChanged)
    Q_PROPERTY(bool shuffle READ shuffle WRITE setShuffle NOTIFY preferencesChanged)
    Q_PROPERTY(bool loop READ loop WRITE setLoop NOTIFY preferencesChanged)
    Q_PROPERTY(bool confirmTrash READ confirmTrash WRITE setConfirmTrash NOTIFY preferencesChanged)
    Q_PROPERTY(bool folderPending READ folderPending NOTIFY stateChanged)
    Q_PROPERTY(bool folderReading READ folderReading NOTIFY stateChanged)
    Q_PROPERTY(bool folderAccessAsked READ folderAccessAsked NOTIFY stateChanged)
    Q_PROPERTY(bool reopenLastFolder READ reopenLastFolder WRITE setReopenLastFolder NOTIFY preferencesChanged)
    Q_PROPERTY(bool scrollChangesPhoto READ scrollChangesPhoto WRITE setScrollChangesPhoto NOTIFY preferencesChanged)
    Q_PROPERTY(int dim READ dim WRITE setDim NOTIFY preferencesChanged)
    Q_PROPERTY(int hideControlsAfter READ hideControlsAfter WRITE setHideControlsAfter NOTIFY preferencesChanged)
    Q_PROPERTY(bool filmstripOnOpen READ filmstripOnOpen WRITE setFilmstripOnOpen NOTIFY preferencesChanged)
    // Whether the photo's information shows a map, which comes from the internet.
    Q_PROPERTY(bool maps READ maps WRITE setMaps NOTIFY preferencesChanged)
    Q_PROPERTY(bool canUndoTrash READ canUndoTrash NOTIFY stateChanged)
    Q_PROPERTY(bool photoOpened READ photoOpened NOTIFY preferencesChanged)
    Q_PROPERTY(bool touring READ touring WRITE setTouring NOTIFY touringChanged)

public:
    ViewerSession();
    void openPath(const QString &file);
    void setActive(bool active);
    void setDisplayProfile(const QColorSpace &target);
    // Whether the display can go brighter than white.
    void setDisplayHdr(bool hdr);
    // Safe to call from the render thread.
    bool showsHdr() const;
    QQuickImageProvider *imageProvider() { return new PhotoProvider(m_frame); }
    QQuickAsyncImageProvider *thumbnailProvider() { return new ThumbnailProvider(m_frame); }
    QObject *photos() { return this; }
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &item, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString path() const;
    QString folderName() const;
    QStringList recentFolders() const;
    QString fileName() const;
    QString thumbnail() const { return thumbnailAt(m_index); }
    Q_INVOKABLE QString thumbnailAt(int row) const;
    QString imageSource() const { return m_source; }
    QString details() const { return m_details; }
    QPointF place() const { return m_place; }
    QString region() const { return m_region; }
    QVariantMap camera() const { return m_camera; }
    QString error() const { return m_error; }
    QString errorAction() const { return m_errorAction; }
    QSize imageSize() const { return m_size; }
    int index() const { return m_index; }
    int count() const { return m_photos.size(); }
    int rotation() const { return m_index < 0 ? 0 : m_angles.value(m_photos.at(m_index).key()); }
    bool favorite() const { return m_stars.paths.contains(path()); }
    bool favoritesOnly() const { return m_onlyStars; }
    QString pair() const { return m_index < 0 ? QString() : m_photos.at(m_index).pair(); }
    bool rawFront() const;
    bool rawFirst() const { return m_rawFirst; }
    bool playing() const { return m_timer.isActive(); }
    bool busy() const { return m_busy; }
    bool canSave() const;
    bool reducedMotion() const;
    int interval() const { return m_timer.interval() / 1000; }
    int sortMode() const { return m_sort; }
    bool groupRaw() const { return m_group; }
    bool shuffle() const { return m_shuffle; }
    bool loop() const { return m_loop; }
    bool confirmTrash() const { return m_confirmTrash; }
    // True from opening a photo until the others in its folder are known, including while macOS asks.
    bool folderPending() const { return m_folderPending; }
    // True while any folder is read, including one left behind that macOS still asks about.
    bool folderReading() const { return m_scansRunning > 0; }
    // Stays true until ShotView restarts, so other first-use questions can wait for a later launch.
    bool folderAccessAsked() const { return m_folderAsked; }
    bool reopenLastFolder() const { return m_reopenLastFolder; }
    bool scrollChangesPhoto() const { return m_scrollChangesPhoto; }
    int dim() const { return m_dim; }
    int hideControlsAfter() const { return m_hideControlsAfter; }
    bool filmstripOnOpen() const { return m_filmstripOnOpen; }
    bool maps() const { return m_maps; }
    void setInterval(int seconds);
    void setSortMode(int order);
    void setGroupRaw(bool group);
    void setShuffle(bool shuffle);
    void setLoop(bool loop);
    void setConfirmTrash(bool confirmTrash);
    void setReopenLastFolder(bool reopenLastFolder);
    void setScrollChangesPhoto(bool scrollChangesPhoto);
    void setDim(int dim);
    void setHideControlsAfter(int hideControlsAfter);
    void setFilmstripOnOpen(bool filmstripOnOpen);
    void setMaps(bool maps);
    // True once a first photo was on screen. The start screen no longer offers its lessons then.
    bool canUndoTrash() const { return !m_trashed.isEmpty(); }
    bool photoOpened() const { return m_photoOpened; }
    // True while the lessons run. A photo that opens ends them. Never stored.
    bool touring() const { return m_touring; }
    void setTouring(bool touring);

    Q_INVOKABLE void openUrl(const QUrl &url);
    Q_INVOKABLE void openFolder(const QUrl &url);
    Q_INVOKABLE void openRecentFolder(const QString &folder);
    Q_INVOKABLE void clearRecentFolders();
    Q_INVOKABLE void restoreLastFolder();
    Q_INVOKABLE void copyPhoto();
    Q_INVOKABLE void copyPath();
    Q_INVOKABLE void revealInFileManager();
    // Opens the system share menu for the current photo, anchored to a rect in window coordinates.
    Q_INVOKABLE void share(QWindow *window, const QRectF &anchor);
    // Tells the user that another app didn't take the photo.
    Q_INVOKABLE void openInFailed(const QString &app);
    Q_INVOKABLE void select(int row);
    Q_INVOKABLE void step(int delta);
    Q_INVOKABLE void toggleFavorite();
    Q_INVOKABLE void toggleFavorites();
    Q_INVOKABLE void rotate(int degrees);
    Q_INVOKABLE void save();
    Q_INVOKABLE void trash();
    // Puts back the last photo moved to the Trash since ShotView opened, then the one before.
    Q_INVOKABLE void undoTrash();
    Q_INVOKABLE void togglePlay();
    // Brings the other file of the pair to the front, and its kind in the pairs that follow.
    Q_INVOKABLE void switchPair();
    Q_INVOKABLE void retry();
    Q_INVOKABLE void closeViewer() { emit closeRequested(); }
    Q_INVOKABLE void clearError();
    Q_INVOKABLE void resolveError();
    Q_INVOKABLE void zoomed(bool active);

signals:
    void viewerRequested();
    void recentFoldersChanged();
    void pathChanged();
    void stateChanged();
    void detailsChanged();
    void failed();
    void copied();
    void trashed();
    // Just before the other file of the pair takes the place of this one.
    void pairSwitching();
    void frameChanged();
    void preferencesChanged();
    void touringChanged();
    void closeRequested();

private:
    void rememberFolder();
    // A photo that was just opened stays, even when the folder doesn't list it.
    // When the scan shows another photo or none, say repeats what that took off the screen.
    void scan(bool restoring = false, const QString &opened = {}, const std::function<void()> &say = {});
    void resetAlbum(QList<Photo> photos, int target);
    void load(bool full = false);
    void startDecode(const Photo &photo, bool full);
    void display(const DecodedPhoto &result, bool full);
    void showFrame(const QImage &image);
    void displayChanged();
    void preload();
    void preloadNext();
    void advance();
    // The action names and runs the one step that can help.
    void fail(const QString &message, const QString &action = {}, std::function<void()> resolve = {});
    bool verifyCurrent();
    void replaceCurrent();
    void cache(const QString &key, const DecodedPhoto &photo);
    void sendRowChanged();
    // Puts the file of a pair in front that the last switch chose.
    bool arrange(Photo &photo) const;

    FavoritesStore m_stars;
    QSettings m_settings;
    QList<Photo> m_photos;
    QHash<QString, int> m_angles;
    QString m_folder, m_source, m_error, m_errorAction, m_details, m_region;
    QPointF m_place;
    QVariantMap m_camera;
    std::function<void()> m_resolve;
    QByteArray m_digest;
    QSize m_size;
    int m_index = -1;
    int m_direction = 0;
    int m_sort = 0;
    bool m_onlyStars = false, m_group = false, m_rawFirst = false, m_shuffle = false;
    bool m_starsShown = false; // Whether m_photos holds only favorites. Until a scan ends, m_onlyStars may differ.
    bool m_loop = false;
    bool m_confirmTrash = true;
    bool m_reopenLastFolder = false;
    bool m_scrollChangesPhoto = false;
    int m_dim = 86;
    int m_hideControlsAfter = 2;
    bool m_filmstripOnOpen = true;
    bool m_maps = true;
    bool m_photoOpened = false;
    bool m_touring = false;
    bool m_folderPending = false, m_folderAsked = false;
    bool m_busy = false, m_full = false, m_zoomed = false;
    int m_scansRunning = 0;
    struct Trashed {
        Photo original; // Where it was, with its RAW, JPEG or HEIC.
        Photo inTrash;
        int row;
        int angle;
        bool favorite;
    };
    QList<Trashed> m_trashed;
    quint64 m_profile = 0;
    quint64 m_scan = 0, m_revision = 0, m_sequence = 0, m_copy = 0;
    bool m_hdr = false;
    std::shared_ptr<DisplayFrame> m_frame = std::make_shared<DisplayFrame>();
    Imaging::Animation m_animation;
    QTimer m_timer;
    QTimer m_settleTimer;
    QSet<int> m_seen;
    QCache<QString, DecodedPhoto> m_cache;
    QList<int> m_preloadRows;
    QSet<QString> m_preloading;
    QThreadPool m_pool;
    QThreadPool m_previewPool;
    QThreadPool m_detailsPool;
};
